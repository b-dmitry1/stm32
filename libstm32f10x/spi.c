#include "spi.h"

#define SPI_IRQ_THRESHOLD    16U

typedef struct
{
	SPI_TypeDef* spi;
	volatile uint32_t* rcc_reg;
	uint32_t rcc_mask;
	int* bus_clk;
	IRQn_Type irqn;
} spi_hw_desc_t;

static const spi_hw_desc_t spi_hw[4] =
{
	{ 0,    0,                  0,                  0,        (IRQn_Type)0 },
	{ SPI1, &RCC->APB2ENR,      RCC_APB2ENR_SPI1EN, &apb2clk, SPI1_IRQn },
	{ SPI2, &RCC->APB1ENR,      RCC_APB1ENR_SPI2EN, &apb1clk, SPI2_IRQn },
#ifdef STM32F10X_CL
	{ SPI3, &RCC->APB1ENR,      RCC_APB1ENR_SPI3EN, &apb1clk, SPI3_IRQn },
#else
	{ 0,    0,                  0,                  0,        (IRQn_Type)0 },
#endif
};

typedef struct
{
	volatile int busy;
	const uint8_t* tx_buf;
	uint32_t tx_rem;
	uint8_t* rx_buf;
	uint32_t rx_rem;
	int cs_port;
	int cs_pin;
	spi_callback_t cb;
} spi_ctx_t;

static spi_ctx_t spi_ctx[4];

static void spi_irq(int port)
{
	SPI_TypeDef* spi = spi_hw[port].spi;
	spi_ctx_t* ctx = &spi_ctx[port];

	if (spi->SR & SPI_SR_RXNE)
	{
		uint8_t data = *(volatile uint8_t*)&spi->DR;

		if (ctx->tx_rem > 0)
		{
			ctx->tx_rem--;
			if (ctx->tx_rem > 0)
			{
				*(volatile uint8_t*)&spi->DR = *ctx->tx_buf++;
				return;
			}
			if (ctx->rx_rem > 0)
			{
				*(volatile uint8_t*)&spi->DR = 0xFF;
				return;
			}
		}
		else if (ctx->rx_rem > 0)
		{
			*ctx->rx_buf++ = data;
			ctx->rx_rem--;
			if (ctx->rx_rem > 0)
			{
				*(volatile uint8_t*)&spi->DR = 0xFF;
				return;
			}
		}

		spi->CR2 &= ~SPI_CR2_RXNEIE;

		if (ctx->cs_port >= 0)
			pin_high(ctx->cs_port, ctx->cs_pin);

		spi_callback_t cb = ctx->cb;
		ctx->busy = 0;

		if (cb != 0)
			cb();
	}
}

void SPI1_IRQHandler(void) { spi_irq(1); }
void SPI2_IRQHandler(void) { spi_irq(2); }
#ifdef SPI3
void SPI3_IRQHandler(void) { spi_irq(3); }
#endif

void spi_open(int port, uint32_t speed_hz, int msb_first)
{
	if (port < 1 || port > 3 || speed_hz == 0)
		return;

	const spi_hw_desc_t* hw = &spi_hw[port];
	if (!hw->spi)
		return;

	SPI_TypeDef* spi = hw->spi;

	*hw->rcc_reg |= hw->rcc_mask;
	(void)*hw->rcc_reg;

	spi->CR1 = 0;
	spi->CR2 = 0;
#ifdef SPI_I2SCFGR_I2SMOD
	spi->I2SCFGR = 0;
#endif

	uint32_t src_clk = (uint32_t)(*hw->bus_clk);
	uint32_t br = 0;
	uint32_t div = 2;
	while (br < 7 && (src_clk / div) > speed_hz)
	{
		br++;
		div <<= 1;
	}

	uint32_t cr1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI | (br << 3);
	if (!msb_first)
		cr1 |= SPI_CR1_LSBFIRST;

	spi->CR1 = cr1;
	spi->CR1 |= SPI_CR1_SPE;

	spi_ctx[port].busy = 0;

	NVIC_EnableIRQ(hw->irqn);
}

void spi_close(int port)
{
	if (port < 1 || port > 3 || !spi_hw[port].spi)
		return;
	NVIC_DisableIRQ(spi_hw[port].irqn);
	spi_hw[port].spi->CR1 = 0;
	spi_ctx[port].busy = 0;
}

int spi_is_busy(int port)
{
	if (port < 1 || port > 3)
		return 0;
	return spi_ctx[port].busy;
}

static void spi_polling_bytes(SPI_TypeDef* spi, const uint8_t* tx, uint8_t* rx, uint32_t len)
{
	for (uint32_t i = 0; i < len; i++)
	{
		while (!(spi->SR & SPI_SR_TXE));
		*(volatile uint8_t*)&spi->DR = tx ? tx[i] : 0xFF;

		while (!(spi->SR & SPI_SR_RXNE));
		uint8_t b = *(volatile uint8_t*)&spi->DR;
		if (rx)
			rx[i] = b;
	}

	while (!(spi->SR & SPI_SR_TXE));
	while (spi->SR & SPI_SR_BSY);
}

void spi_transfer(int port,
                  int cs_port, int cs_pin,
                  const void *tx_buf, uint32_t tx_len,
                  void *rx_buf, uint32_t rx_len,
                  spi_callback_t cb)
{
	if (port < 1 || port > 3 || !spi_hw[port].spi)
		return;

	while (spi_ctx[port].busy);

	uint32_t total_len = (tx_buf ? tx_len : 0) + (rx_buf ? rx_len : 0);
	if (total_len == 0)
	{
		if (cb) cb();
		return;
	}

	SPI_TypeDef* spi = spi_hw[port].spi;

	if (cs_port >= 0)
		pin_low(cs_port, cs_pin);

	if (total_len < SPI_IRQ_THRESHOLD || cb == 0)
	{
		if (tx_buf && tx_len > 0)
			spi_polling_bytes(spi, (const uint8_t*)tx_buf, 0, tx_len);
		if (rx_buf && rx_len > 0)
			spi_polling_bytes(spi, 0, (uint8_t*)rx_buf, rx_len);

		if (cs_port >= 0)
			pin_high(cs_port, cs_pin);
		if (cb)
			cb();
		return;
	}

	spi_ctx_t* ctx = &spi_ctx[port];
	ctx->tx_buf = (const uint8_t*)tx_buf;
	ctx->tx_rem = tx_buf ? tx_len : 0;
	ctx->rx_buf = (uint8_t*)rx_buf;
	ctx->rx_rem = rx_buf ? rx_len : 0;
	ctx->cs_port = cs_port;
	ctx->cs_pin = cs_pin;
	ctx->cb = cb;
	ctx->busy = 1;

	(void)spi->DR;

	spi->CR2 |= SPI_CR2_RXNEIE;

	if (ctx->tx_rem > 0)
	{
		*(volatile uint8_t*)&spi->DR = *ctx->tx_buf++;
	}
	else
	{
		*(volatile uint8_t*)&spi->DR = 0xFF;
	}
}
