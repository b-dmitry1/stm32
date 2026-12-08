#include "i2c.h"

typedef struct
{
	I2C_TypeDef* i2c;
	uint32_t rcc_mask;
	IRQn_Type ev_irqn;
	IRQn_Type er_irqn;
} i2c_hw_desc_t;

static const i2c_hw_desc_t i2c_hw[4] =
{
	{ 0,    0,                  (IRQn_Type)0, (IRQn_Type)0 },
	{ I2C1, RCC_APB1ENR_I2C1EN, I2C1_EV_IRQn, I2C1_ER_IRQn },
	{ I2C2, RCC_APB1ENR_I2C2EN, I2C2_EV_IRQn, I2C2_ER_IRQn },
	{ I2C3, RCC_APB1ENR_I2C3EN, I2C3_EV_IRQn, I2C3_ER_IRQn },
};

typedef enum
{
	I2C_STATE_IDLE = 0,
	I2C_STATE_ADDR_TX,
	I2C_STATE_TX,
	I2C_STATE_TX2,
	I2C_STATE_ADDR_RX,
	I2C_STATE_RX
} i2c_state_t;

typedef struct
{
	volatile i2c_state_t state;
	volatile int status;
	uint8_t dev_addr;

	const uint8_t* tx_buf;
	uint32_t tx_rem;

	const uint8_t* tx2_buf;
	uint32_t tx2_rem;

	uint8_t* rx_buf;
	uint32_t rx_rem;

	i2c_callback_t cb;
} i2c_ctx_t;

static i2c_ctx_t i2c_ctx[4];

static void i2c_finish(int port, int status)
{
	I2C_TypeDef* i2c = i2c_hw[port].i2c;
	i2c_ctx_t* ctx = &i2c_ctx[port];

	i2c->CR2 &= ~(I2C_CR2_ITEVTEN | I2C_CR2_ITBUFEN | I2C_CR2_ITERREN);

	ctx->status = status;
	i2c_callback_t cb = ctx->cb;
	ctx->state = I2C_STATE_IDLE;

	if (cb != 0)
		cb(status);
}

static void i2c_ev_irq(int port)
{
	I2C_TypeDef* i2c = i2c_hw[port].i2c;
	i2c_ctx_t* ctx = &i2c_ctx[port];
	uint32_t sr1 = i2c->SR1;

	if (sr1 & I2C_SR1_SB)
	{
		if (ctx->state == I2C_STATE_ADDR_TX)
		{
			i2c->DR = (uint8_t)(ctx->dev_addr << 1);
		}
		else if (ctx->state == I2C_STATE_ADDR_RX)
		{
			i2c->DR = (uint8_t)((ctx->dev_addr << 1) | 1U);
		}
		return;
	}

	if (sr1 & I2C_SR1_ADDR)
	{
		if (ctx->state == I2C_STATE_ADDR_TX)
		{
			(void)i2c->SR1;
			(void)i2c->SR2;

			ctx->state = (ctx->tx_rem > 0) ? I2C_STATE_TX : I2C_STATE_TX2;
			i2c->CR2 |= I2C_CR2_ITBUFEN;
		}
		else if (ctx->state == I2C_STATE_ADDR_RX)
		{
			if (ctx->rx_rem == 1U)
			{
				i2c->CR1 &= ~I2C_CR1_ACK;
				__disable_irq();
				(void)i2c->SR1;
				(void)i2c->SR2;
				i2c->CR1 |= I2C_CR1_STOP;
				__enable_irq();
			}
			else
			{
				i2c->CR1 |= I2C_CR1_ACK;
				(void)i2c->SR1;
				(void)i2c->SR2;
			}
			ctx->state = I2C_STATE_RX;
			i2c->CR2 |= I2C_CR2_ITBUFEN;
		}
		return;
	}

	if (ctx->state == I2C_STATE_TX || ctx->state == I2C_STATE_TX2)
	{
		if (sr1 & I2C_SR1_TXE)
		{
			if (ctx->state == I2C_STATE_TX)
			{
				if (ctx->tx_rem > 0)
				{
					i2c->DR = *ctx->tx_buf++;
					ctx->tx_rem--;
					return;
				}
				else if (ctx->tx2_buf != 0 && ctx->tx2_rem > 0)
				{
					ctx->state = I2C_STATE_TX2;
					i2c->DR = *ctx->tx2_buf++;
					ctx->tx2_rem--;
					return;
				}
			}
			else if (ctx->state == I2C_STATE_TX2 && ctx->tx2_rem > 0)
			{
				i2c->DR = *ctx->tx2_buf++;
				ctx->tx2_rem--;
				return;
			}

			i2c->CR2 &= ~I2C_CR2_ITBUFEN;
		}

		if (sr1 & I2C_SR1_BTF)
		{
			if (ctx->rx_buf != 0 && ctx->rx_rem > 0)
			{
				ctx->state = I2C_STATE_ADDR_RX;
				i2c->CR1 |= I2C_CR1_START;
			}
			else
			{
				i2c->CR1 |= I2C_CR1_STOP;
				i2c_finish(port, I2C_OK);
			}
		}
		return;
	}

	if (ctx->state == I2C_STATE_RX && (sr1 & I2C_SR1_RXNE))
	{
		if (ctx->rx_rem == 2U)
		{
			i2c->CR1 &= ~I2C_CR1_ACK;
			i2c->CR1 |= I2C_CR1_STOP;
		}

		if (ctx->rx_rem > 0)
		{
			*ctx->rx_buf++ = (uint8_t)i2c->DR;
			ctx->rx_rem--;
		}

		if (ctx->rx_rem == 0)
		{
			i2c_finish(port, I2C_OK);
		}
	}
}

static void i2c_er_irq(int port)
{
	I2C_TypeDef* i2c = i2c_hw[port].i2c;
	uint32_t sr1 = i2c->SR1;

	i2c->SR1 = ~(I2C_SR1_AF | I2C_SR1_BERR | I2C_SR1_ARLO | I2C_SR1_OVR | I2C_SR1_TIMEOUT);

	if (sr1 & I2C_SR1_AF)
	{
		i2c->CR1 |= I2C_CR1_STOP;
		i2c_finish(port, I2C_ERR_NACK);
	}
	else
	{
		i2c->CR1 |= I2C_CR1_STOP;
		i2c_finish(port, I2C_ERR_BUS);
	}
}

void I2C1_EV_IRQHandler(void) { i2c_ev_irq(1); }
void I2C1_ER_IRQHandler(void) { i2c_er_irq(1); }
void I2C2_EV_IRQHandler(void) { i2c_ev_irq(2); }
void I2C2_ER_IRQHandler(void) { i2c_er_irq(2); }
void I2C3_EV_IRQHandler(void) { i2c_ev_irq(3); }
void I2C3_ER_IRQHandler(void) { i2c_er_irq(3); }

void i2c_open(int port, uint32_t speed_hz)
{
	if (port < 1 || port > 3 || speed_hz == 0)
		return;

	const i2c_hw_desc_t* hw = &i2c_hw[port];
	I2C_TypeDef* i2c = hw->i2c;

	RCC->APB1ENR |= hw->rcc_mask;
	(void)RCC->APB1ENR;

	i2c->CR1 = I2C_CR1_SWRST;
	(void)i2c->CR1;
	i2c->CR1 = 0;

	uint32_t pclk1 = (uint32_t)apb1clk;
	uint32_t freq_mhz = pclk1 / 1000000UL;
	if (freq_mhz < 2U)
		freq_mhz = 2U;
	if (freq_mhz > 50U)
		freq_mhz = 50U;

	i2c->CR2 = freq_mhz;

	if (speed_hz <= 100000UL)
	{
		uint32_t ccr = pclk1 / (speed_hz * 2UL);
		if (ccr < 4U)
			ccr = 4U;
		i2c->CCR = ccr;
		i2c->TRISE = freq_mhz + 1U;
	}
	else
	{
		uint32_t ccr = pclk1 / (speed_hz * 3UL);
		if (ccr < 1U)
			ccr = 1U;
		i2c->CCR = I2C_CCR_FS | ccr;
		i2c->TRISE = ((freq_mhz * 300UL) / 1000UL) + 1U;
	}

	i2c->CR1 = I2C_CR1_PE;

	i2c_ctx[port].state = I2C_STATE_IDLE;

	NVIC_EnableIRQ(hw->ev_irqn);
	NVIC_EnableIRQ(hw->er_irqn);
}

void i2c_close(int port)
{
	if (port < 1 || port > 3)
		return;
	NVIC_DisableIRQ(i2c_hw[port].ev_irqn);
	NVIC_DisableIRQ(i2c_hw[port].er_irqn);
	i2c_hw[port].i2c->CR1 = 0;
	i2c_ctx[port].state = I2C_STATE_IDLE;
}

int i2c_is_busy(int port)
{
	if (port < 1 || port > 3)
		return 0;
	return (i2c_ctx[port].state != I2C_STATE_IDLE);
}

static int i2c_start_transaction(int port, uint8_t dev_addr,
	const void* tx_buf, uint32_t tx_len,
	const void* tx2_buf, uint32_t tx2_len,
	void* rx_buf, uint32_t rx_len,
	i2c_callback_t cb)
{
	if (port < 1 || port > 3)
		return I2C_ERR_BUS;

	i2c_ctx_t* ctx = &i2c_ctx[port];
	I2C_TypeDef* i2c = i2c_hw[port].i2c;

	while (ctx->state != I2C_STATE_IDLE);

	uint32_t timeout = 100000UL;
	while ((i2c->CR1 & I2C_CR1_STOP) && --timeout);
	if (timeout == 0)
	{
		if (cb) cb(I2C_ERR_TIMEOUT);
		return I2C_ERR_TIMEOUT;
	}

	ctx->dev_addr = dev_addr;
	ctx->tx_buf = (const uint8_t*)tx_buf;
	ctx->tx_rem = tx_buf ? tx_len : 0;
	ctx->tx2_buf = (const uint8_t*)tx2_buf;
	ctx->tx2_rem = tx2_buf ? tx2_len : 0;
	ctx->rx_buf = (uint8_t*)rx_buf;
	ctx->rx_rem = rx_buf ? rx_len : 0;
	ctx->cb = cb;
	ctx->status = I2C_OK;

	if (ctx->tx_rem > 0 || ctx->tx2_rem > 0)
	{
		ctx->state = I2C_STATE_ADDR_TX;
	}
	else if (ctx->rx_rem > 0)
	{
		ctx->state = I2C_STATE_ADDR_RX;
	}
	else
	{
		if (cb) cb(I2C_OK);
		return I2C_OK;
	}

	i2c->CR2 |= I2C_CR2_ITEVTEN | I2C_CR2_ITERREN;
	i2c->CR1 |= I2C_CR1_START;

	if (cb == 0)
	{
		while (ctx->state != I2C_STATE_IDLE);
		return ctx->status;
	}

	return I2C_OK;
}

int i2c_transfer(int port, uint8_t dev_addr,
	const void* tx_buf, uint32_t tx_len,
	void* rx_buf, uint32_t rx_len,
	i2c_callback_t cb)
{
	return i2c_start_transaction(port, dev_addr, tx_buf, tx_len, 0, 0, rx_buf, rx_len, cb);
}

int i2c_write_two(int port, uint8_t dev_addr,
	const void* hdr_buf, uint32_t hdr_len,
	const void* data_buf, uint32_t data_len,
	i2c_callback_t cb)
{
	return i2c_start_transaction(port, dev_addr, hdr_buf, hdr_len, data_buf, data_len, 0, 0, cb);
}
