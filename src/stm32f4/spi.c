#include "spi.h"

typedef struct
{
	SPI_TypeDef* spi;
	volatile uint32_t* rcc_reg;
	uint32_t rcc_mask;
	int* bus_clk;
	DMA_TypeDef* dma;
	uint32_t dma_rcc_mask;
	DMA_Stream_TypeDef* dma_rx;
	DMA_Stream_TypeDef* dma_tx;
	IRQn_Type dma_rx_irqn;
	uint8_t dma_rx_channel;
	uint8_t dma_tx_channel;
	uint8_t dma_rx_stream_idx;
	uint8_t dma_tx_stream_idx;
} spi_hw_desc_t;

static const spi_hw_desc_t spi_hw[5] =
{
	{ 0, 0, 0, 0, 0, 0, 0, 0, (IRQn_Type)0, 0, 0, 0, 0 },
	{ SPI1, &RCC->APB2ENR, RCC_APB2ENR_SPI1EN, &apb2clk, DMA2, RCC_AHB1ENR_DMA2EN, DMA2_Stream0, DMA2_Stream3, DMA2_Stream0_IRQn, 3, 3, 0, 3 },
	{ SPI2, &RCC->APB1ENR, RCC_APB1ENR_SPI2EN, &apb1clk, DMA1, RCC_AHB1ENR_DMA1EN, DMA1_Stream3, DMA1_Stream4, DMA1_Stream3_IRQn, 0, 0, 3, 4 },
	{ SPI3, &RCC->APB1ENR, RCC_APB1ENR_SPI3EN, &apb1clk, DMA1, RCC_AHB1ENR_DMA1EN, DMA1_Stream0, DMA1_Stream5, DMA1_Stream0_IRQn, 0, 0, 0, 5 },
#ifdef SPI4
	{ SPI4, &RCC->APB2ENR, RCC_APB2ENR_SPI4EN, &apb2clk, DMA2, RCC_AHB1ENR_DMA2EN, DMA2_Stream4, DMA2_Stream1, DMA2_Stream4_IRQn, 5, 4, 4, 1 },
#else
	{ 0, 0, 0, 0, 0, 0, 0, 0, (IRQn_Type)0, 0, 0, 0, 0 },
#endif
};

typedef enum
{
	SPI_STATE_IDLE = 0,
	SPI_STATE_DMA_TX,
	SPI_STATE_DMA_RX
} spi_state_t;

typedef struct
{
	volatile spi_state_t state;
	const uint8_t* tx_buf;
	uint32_t tx_len;
	uint8_t* rx_buf;
	uint32_t rx_len;
	int cs_port;
	int cs_pin;
	spi_callback_t cb;
} spi_ctx_t;

static spi_ctx_t spi_ctx[5];
static uint8_t dummy_tx = 0xFF;
static uint8_t dummy_rx;

static inline void dma_clear_flags(DMA_TypeDef* dma, uint8_t stream_idx)
{
	static const uint8_t bit_offset[4] = { 0, 6, 16, 22 };
	uint32_t mask = 0x3DUL << bit_offset[stream_idx & 3U];
	if (stream_idx < 4U)
		dma->LIFCR = mask;
	else
		dma->HIFCR = mask;
}

static inline int is_dma_accessible(const void* ptr, uint32_t len)
{
	if (!ptr || len == 0)
		return 1;
	uintptr_t addr = (uintptr_t)ptr;
	if (addr >= 0x10000000UL && addr < 0x20000000UL)
		return 0;
	return 1;
}

static void spi_start_dma_phase(int port, const void* tx, void* rx, uint32_t len)
{
	const spi_hw_desc_t* hw = &spi_hw[port];
	SPI_TypeDef* spi = hw->spi;
	DMA_Stream_TypeDef* s_rx = hw->dma_rx;
	DMA_Stream_TypeDef* s_tx = hw->dma_tx;

	s_rx->CR &= ~DMA_SxCR_EN;
	s_tx->CR &= ~DMA_SxCR_EN;
	while ((s_rx->CR & DMA_SxCR_EN) || (s_tx->CR & DMA_SxCR_EN));

	spi->CR2 &= ~(SPI_CR2_TXDMAEN | SPI_CR2_RXDMAEN);

	(void)spi->DR;
	(void)spi->SR;

	dma_clear_flags(hw->dma, hw->dma_rx_stream_idx);
	dma_clear_flags(hw->dma, hw->dma_tx_stream_idx);

	s_rx->PAR = (uint32_t)&spi->DR;
	uint32_t rx_cr = ((uint32_t)hw->dma_rx_channel << 25) | DMA_SxCR_TCIE | DMA_SxCR_PL_1;
	if (rx != 0)
	{
		s_rx->M0AR = (uint32_t)rx;
		rx_cr |= DMA_SxCR_MINC;
	}
	else
	{
		s_rx->M0AR = (uint32_t)&dummy_rx;
	}
	s_rx->CR = rx_cr;
	s_rx->NDTR = len;

	s_tx->PAR = (uint32_t)&spi->DR;
	uint32_t tx_cr = ((uint32_t)hw->dma_tx_channel << 25) | DMA_SxCR_DIR_0 | DMA_SxCR_PL_0;
	if (tx != 0)
	{
		s_tx->M0AR = (uint32_t)tx;
		tx_cr |= DMA_SxCR_MINC;
	}
	else
	{
		dummy_tx = 0xFF;
		s_tx->M0AR = (uint32_t)&dummy_tx;
	}
	s_tx->CR = tx_cr;
	s_tx->NDTR = len;

	s_rx->CR |= DMA_SxCR_EN;
	s_tx->CR |= DMA_SxCR_EN;
	spi->CR2 |= SPI_CR2_RXDMAEN | SPI_CR2_TXDMAEN;
}

static void spi_dma_rx_irq(int port)
{
	const spi_hw_desc_t* hw = &spi_hw[port];
	spi_ctx_t* ctx = &spi_ctx[port];
	SPI_TypeDef* spi = hw->spi;

	dma_clear_flags(hw->dma, hw->dma_rx_stream_idx);
	dma_clear_flags(hw->dma, hw->dma_tx_stream_idx);

	while (!(spi->SR & SPI_SR_TXE));
	while (spi->SR & SPI_SR_BSY);

	spi->CR2 &= ~(SPI_CR2_TXDMAEN | SPI_CR2_RXDMAEN);

	if (ctx->state == SPI_STATE_DMA_TX && ctx->rx_buf != 0 && ctx->rx_len > 0)
	{
		ctx->state = SPI_STATE_DMA_RX;
		spi_start_dma_phase(port, 0, ctx->rx_buf, ctx->rx_len);
		return;
	}

	if (ctx->cs_port >= 0)
		pin_high(ctx->cs_port, ctx->cs_pin);

	spi_callback_t cb = ctx->cb;
	ctx->state = SPI_STATE_IDLE;

	if (cb != 0)
		cb();
}

void DMA2_Stream0_IRQHandler(void) { spi_dma_rx_irq(1); }
void DMA1_Stream3_IRQHandler(void) { spi_dma_rx_irq(2); }
void DMA1_Stream0_IRQHandler(void) { spi_dma_rx_irq(3); }
#ifdef SPI4
void DMA2_Stream4_IRQHandler(void) { spi_dma_rx_irq(4); }
#endif

void spi_open(int port, uint32_t speed_hz, int msb_first)
{
	if (port < 1 || port > 4 || speed_hz == 0)
		return;

	const spi_hw_desc_t* hw = &spi_hw[port];
	if (!hw->spi)
		return;

	SPI_TypeDef* spi = hw->spi;

	RCC->AHB1ENR |= hw->dma_rcc_mask;
	(void)RCC->AHB1ENR;

	*hw->rcc_reg |= hw->rcc_mask;
	(void)*hw->rcc_reg;

	spi->CR1 = 0;
	spi->CR2 = 0;
	spi->I2SCFGR = 0;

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

	spi_ctx[port].state = SPI_STATE_IDLE;

	NVIC_EnableIRQ(hw->dma_rx_irqn);
}

void spi_close(int port)
{
	if (port < 1 || port > 4 || !spi_hw[port].spi)
		return;
	NVIC_DisableIRQ(spi_hw[port].dma_rx_irqn);
	spi_hw[port].spi->CR1 = 0;
	spi_ctx[port].state = SPI_STATE_IDLE;
}

int spi_is_busy(int port)
{
	if (port < 1 || port > 4)
		return 0;
	return (spi_ctx[port].state != SPI_STATE_IDLE);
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
	if (port < 1 || port > 4 || !spi_hw[port].spi)
		return;

	while (spi_ctx[port].state != SPI_STATE_IDLE);

	uint32_t total_len = (tx_buf ? tx_len : 0) + (rx_buf ? rx_len : 0);
	if (total_len == 0)
	{
		if (cb) cb();
		return;
	}

	if (cs_port >= 0)
		pin_low(cs_port, cs_pin);

	int use_dma = (total_len >= SPI_DMA_THRESHOLD)
		&& is_dma_accessible(tx_buf, tx_len)
		&& is_dma_accessible(rx_buf, rx_len);

	if (!use_dma)
	{
		SPI_TypeDef* spi = spi_hw[port].spi;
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
	ctx->tx_len = tx_buf ? tx_len : 0;
	ctx->rx_buf = (uint8_t*)rx_buf;
	ctx->rx_len = rx_buf ? rx_len : 0;
	ctx->cs_port = cs_port;
	ctx->cs_pin = cs_pin;
	ctx->cb = cb;

	if (ctx->tx_len > 0)
	{
		ctx->state = SPI_STATE_DMA_TX;
		spi_start_dma_phase(port, ctx->tx_buf, 0, ctx->tx_len);
	}
	else
	{
		ctx->state = SPI_STATE_DMA_RX;
		spi_start_dma_phase(port, 0, ctx->rx_buf, ctx->rx_len);
	}

	if (cb == 0)
	{
		while (ctx->state != SPI_STATE_IDLE);
	}
}
