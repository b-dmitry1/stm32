#include "i2c.h"

typedef struct
{
	I2C_TypeDef* i2c;
	volatile uint32_t* rcc_reg;
	uint32_t rcc_mask;
	IRQn_Type ev_irqn;
	IRQn_Type er_irqn;
} i2c_hw_desc_t;

static const i2c_hw_desc_t i2c_hw[5] =
{
	{ 0, 0, 0, (IRQn_Type)0, (IRQn_Type)0 },
	{ I2C1, &RCC->APB1LENR, RCC_APB1LENR_I2C1EN, I2C1_EV_IRQn, I2C1_ER_IRQn },
	{ I2C2, &RCC->APB1LENR, RCC_APB1LENR_I2C2EN, I2C2_EV_IRQn, I2C2_ER_IRQn },
	{ I2C3, &RCC->APB1LENR, RCC_APB1LENR_I2C3EN, I2C3_EV_IRQn, I2C3_ER_IRQn },
	{ I2C4, &RCC->APB4ENR,  RCC_APB4ENR_I2C4EN,  I2C4_EV_IRQn, I2C4_ER_IRQn },
};

typedef enum
{
	I2C_STATE_IDLE = 0,
	I2C_STATE_TX,
	I2C_STATE_TX2,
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

static i2c_ctx_t i2c_ctx[5];

static void i2c_finish(int port, int status)
{
	I2C_TypeDef* i2c = i2c_hw[port].i2c;
	i2c_ctx_t* ctx = &i2c_ctx[port];

	i2c->CR1 &= ~(I2C_CR1_TXIE | I2C_CR1_RXIE | I2C_CR1_TCIE | I2C_CR1_STOPIE | I2C_CR1_NACKIE | I2C_CR1_ERRIE);
	i2c->ICR = 0xFFFFFFFFUL;

	ctx->status = status;
	i2c_callback_t cb = ctx->cb;
	ctx->state = I2C_STATE_IDLE;

	if (cb != 0)
		cb(status);
}

static void i2c_setup_chunk(I2C_TypeDef* i2c, uint8_t dev_addr, uint32_t len, int is_read, int has_next_phase, int generate_start)
{
	uint32_t cr2 = ((uint32_t)(dev_addr & 0x7FU) << 1) & I2C_CR2_SADD_Msk;

	if (is_read)
		cr2 |= I2C_CR2_RD_WRN;

	if (len > 255U)
	{
		cr2 |= (255UL << I2C_CR2_NBYTES_Pos) | I2C_CR2_RELOAD;
	}
	else
	{
		cr2 |= (len << I2C_CR2_NBYTES_Pos);
		if (has_next_phase)
			cr2 |= I2C_CR2_RELOAD;
		else
			cr2 |= I2C_CR2_AUTOEND;
	}

	if (generate_start)
		cr2 |= I2C_CR2_START;

	i2c->CR2 = cr2;
}

static void i2c_start_phase(int port, int generate_start)
{
	I2C_TypeDef* i2c = i2c_hw[port].i2c;
	i2c_ctx_t* ctx = &i2c_ctx[port];

	if (ctx->state == I2C_STATE_TX)
	{
		int has_tx2 = (ctx->tx2_buf != 0 && ctx->tx2_rem > 0);
		int has_rx = (ctx->rx_buf != 0 && ctx->rx_rem > 0);

		uint32_t cr2 = ((uint32_t)(ctx->dev_addr & 0x7FU) << 1) & I2C_CR2_SADD_Msk;
		if (ctx->tx_rem > 255U)
		{
			cr2 |= (255UL << I2C_CR2_NBYTES_Pos) | I2C_CR2_RELOAD;
		}
		else
		{
			cr2 |= (ctx->tx_rem << I2C_CR2_NBYTES_Pos);
			if (has_tx2)
				cr2 |= I2C_CR2_RELOAD;
			else if (!has_rx)
				cr2 |= I2C_CR2_AUTOEND;
		}
		if (generate_start)
			cr2 |= I2C_CR2_START;
		i2c->CR2 = cr2;
	}
	else if (ctx->state == I2C_STATE_TX2)
	{
		int has_rx = (ctx->rx_buf != 0 && ctx->rx_rem > 0);
		uint32_t cr2 = ((uint32_t)(ctx->dev_addr & 0x7FU) << 1) & I2C_CR2_SADD_Msk;
		if (ctx->tx2_rem > 255U)
		{
			cr2 |= (255UL << I2C_CR2_NBYTES_Pos) | I2C_CR2_RELOAD;
		}
		else
		{
			cr2 |= (ctx->tx2_rem << I2C_CR2_NBYTES_Pos);
			if (!has_rx)
				cr2 |= I2C_CR2_AUTOEND;
		}
		i2c->CR2 = cr2;
	}
	else if (ctx->state == I2C_STATE_RX)
	{
		i2c_setup_chunk(i2c, ctx->dev_addr, ctx->rx_rem, 1, 0, generate_start);
	}
}

static void i2c_ev_irq(int port)
{
	I2C_TypeDef* i2c = i2c_hw[port].i2c;
	i2c_ctx_t* ctx = &i2c_ctx[port];
	uint32_t isr = i2c->ISR;

	if (isr & I2C_ISR_NACKF)
	{
		i2c->ICR = I2C_ICR_NACKCF;
		i2c_finish(port, I2C_ERR_NACK);
		return;
	}

	if (isr & I2C_ISR_TXIS)
	{
		if (ctx->state == I2C_STATE_TX && ctx->tx_rem > 0)
		{
			i2c->TXDR = *ctx->tx_buf++;
			ctx->tx_rem--;
		}
		else if (ctx->state == I2C_STATE_TX2 && ctx->tx2_rem > 0)
		{
			i2c->TXDR = *ctx->tx2_buf++;
			ctx->tx2_rem--;
		}
	}

	if (isr & I2C_ISR_RXNE)
	{
		if (ctx->state == I2C_STATE_RX && ctx->rx_rem > 0)
		{
			*ctx->rx_buf++ = (uint8_t)i2c->RXDR;
			ctx->rx_rem--;
		}
		else
		{
			(void)i2c->RXDR;
		}
	}

	if (isr & I2C_ISR_TCR)
	{
		if (ctx->state == I2C_STATE_TX)
		{
			if (ctx->tx_rem > 0)
			{
				i2c_start_phase(port, 0);
			}
			else if (ctx->tx2_buf != 0 && ctx->tx2_rem > 0)
			{
				ctx->state = I2C_STATE_TX2;
				i2c_start_phase(port, 0);
			}
		}
		else if (ctx->state == I2C_STATE_TX2 && ctx->tx2_rem > 0)
		{
			i2c_start_phase(port, 0);
		}
		else if (ctx->state == I2C_STATE_RX && ctx->rx_rem > 0)
		{
			i2c_start_phase(port, 0);
		}
	}

	if (isr & I2C_ISR_TC)
	{
		if (ctx->rx_buf != 0 && ctx->rx_rem > 0)
		{
			ctx->state = I2C_STATE_RX;
			i2c_start_phase(port, 1);
		}
		else
		{
			i2c->CR2 |= I2C_CR2_STOP;
		}
	}

	if (isr & I2C_ISR_STOPF)
	{
		i2c->ICR = I2C_ICR_STOPCF;
		i2c_finish(port, I2C_OK);
	}
}

static void i2c_er_irq(int port)
{
	I2C_TypeDef* i2c = i2c_hw[port].i2c;
	i2c->ICR = I2C_ICR_BERRCF | I2C_ICR_ARLOCF | I2C_ICR_OVRCF | I2C_ICR_TIMOUTCF;
	i2c_finish(port, I2C_ERR_BUS);
}

static uint32_t i2c_make_timing(uint32_t clk, uint32_t speed_hz)
{
	uint32_t period;
	uint32_t presc = 0;
	uint32_t ticks, high, low, scldel, su_ns;
	uint64_t denom;

	if (clk == 0 || speed_hz == 0)
		return 0;

	period = clk / speed_hz;
	while (presc < 15 && (period / (presc + 1)) > 400)
		presc++;

	ticks = period / (presc + 1);
	if (ticks < 4)
		ticks = 4;
	high = (ticks * 2) / 5;
	if (high < 1)
		high = 1;
	low = ticks - high;
	if (low < 1)
		low = 1;
	if (high > 256)
		high = 256;
	if (low > 256)
		low = 256;

	su_ns = (speed_hz >= 400000UL) ? 100UL : 250UL;
	denom = 1000000000ULL * (presc + 1);
	scldel = (uint32_t)(((uint64_t)su_ns * clk + denom - 1) / denom);
	if (scldel < 1)
		scldel = 1;
	if (scldel > 16)
		scldel = 16;

	return ((presc & 0x0FU) << 28)
	     | (((scldel - 1U) & 0x0FU) << 20)
	     | (((high - 1U) & 0xFFU) << 8)
	     | ((low - 1U) & 0xFFU);
}

void I2C1_EV_IRQHandler(void) { i2c_ev_irq(1); }
void I2C1_ER_IRQHandler(void) { i2c_er_irq(1); }
void I2C2_EV_IRQHandler(void) { i2c_ev_irq(2); }
void I2C2_ER_IRQHandler(void) { i2c_er_irq(2); }
void I2C3_EV_IRQHandler(void) { i2c_ev_irq(3); }
void I2C3_ER_IRQHandler(void) { i2c_er_irq(3); }
void I2C4_EV_IRQHandler(void) { i2c_ev_irq(4); }
void I2C4_ER_IRQHandler(void) { i2c_er_irq(4); }

void i2c_open(int port, uint32_t speed_hz)
{
	if (port < 1 || port > 4 || speed_hz == 0)
		return;

	const i2c_hw_desc_t* hw = &i2c_hw[port];
	I2C_TypeDef* i2c = hw->i2c;

	if (port <= 3)
	{
#ifdef STM32H7B0xx
		RCC->CDCCIP2R = (RCC->CDCCIP2R & ~RCC_CDCCIP2R_I2C123SEL) | (2UL << RCC_CDCCIP2R_I2C123SEL_Pos);
#else
		RCC->D2CCIP2R = (RCC->D2CCIP2R & ~RCC_D2CCIP2R_I2C123SEL) | (2UL << RCC_D2CCIP2R_I2C123SEL_Pos);
#endif
	}
	else
	{
#ifdef STM32H7B0xx
		RCC->SRDCCIPR = (RCC->SRDCCIPR & ~RCC_SRDCCIPR_I2C4SEL) | (2UL << RCC_SRDCCIPR_I2C4SEL_Pos);
#else
		RCC->D3CCIPR = (RCC->D3CCIPR & ~RCC_D3CCIPR_I2C4SEL) | (2UL << RCC_D3CCIPR_I2C4SEL_Pos);
#endif
	}

	*hw->rcc_reg |= hw->rcc_mask;
	(void)*hw->rcc_reg;

	i2c->CR1 = 0;

	i2c->TIMINGR = i2c_make_timing((uint32_t)i2cclk, speed_hz);

	i2c->ICR = 0xFFFFFFFFUL;
	i2c->CR1 = I2C_CR1_PE;

	i2c_ctx[port].state = I2C_STATE_IDLE;

	NVIC_EnableIRQ(hw->ev_irqn);
	NVIC_EnableIRQ(hw->er_irqn);
}

void i2c_close(int port)
{
	if (port < 1 || port > 4)
		return;
	NVIC_DisableIRQ(i2c_hw[port].ev_irqn);
	NVIC_DisableIRQ(i2c_hw[port].er_irqn);
	i2c_hw[port].i2c->CR1 = 0;
	i2c_ctx[port].state = I2C_STATE_IDLE;
}

int i2c_is_busy(int port)
{
	if (port < 1 || port > 4)
		return 0;
	return (i2c_ctx[port].state != I2C_STATE_IDLE);
}

static int i2c_start_transaction(int port, uint8_t dev_addr,
	const void* tx_buf, uint32_t tx_len,
	const void* tx2_buf, uint32_t tx2_len,
	void* rx_buf, uint32_t rx_len,
	i2c_callback_t cb)
{
	if (port < 1 || port > 4)
		return I2C_ERR_BUS;

	i2c_ctx_t* ctx = &i2c_ctx[port];
	I2C_TypeDef* i2c = i2c_hw[port].i2c;

	while (ctx->state != I2C_STATE_IDLE);

	if (i2c->ISR & I2C_ISR_BUSY)
	{
		i2c->CR1 &= ~I2C_CR1_PE;
		(void)i2c->CR1;
		i2c->CR1 |= I2C_CR1_PE;
		if (i2c->ISR & I2C_ISR_BUSY)
		{
			if (cb) cb(I2C_ERR_BUS);
			return I2C_ERR_BUS;
		}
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

	if (ctx->tx_rem > 0)
	{
		ctx->state = I2C_STATE_TX;
	}
	else if (ctx->rx_rem > 0)
	{
		ctx->state = I2C_STATE_RX;
	}
	else
	{
		if (cb) cb(I2C_OK);
		return I2C_OK;
	}

	i2c->ICR = 0xFFFFFFFFUL;
	i2c_start_phase(port, 1);

	i2c->CR1 |= I2C_CR1_TXIE | I2C_CR1_RXIE | I2C_CR1_TCIE | I2C_CR1_STOPIE | I2C_CR1_NACKIE | I2C_CR1_ERRIE;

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
