#include "spi.h"

#define DMA_REQUEST_SPI1_RX  37U
#define DMA_REQUEST_SPI1_TX  38U
#define DMA_REQUEST_SPI2_RX  39U
#define DMA_REQUEST_SPI2_TX  40U
#define DMA_REQUEST_SPI3_RX  61U
#define DMA_REQUEST_SPI3_TX  62U
#define DMA_REQUEST_SPI4_RX  83U
#define DMA_REQUEST_SPI4_TX  84U

typedef struct
{
	SPI_TypeDef* spi;
	volatile uint32_t* rcc_reg;
	uint32_t rcc_mask;
	DMA_Stream_TypeDef* dma_rx;
	DMA_Stream_TypeDef* dma_tx;
	IRQn_Type dma_rx_irqn;
	uint8_t dmamux_rx_req;
	uint8_t dmamux_tx_req;
	uint8_t dma_rx_stream_idx;
	uint8_t dma_tx_stream_idx;
} spi_hw_desc_t;

static const spi_hw_desc_t spi_hw[5] =
{
	{ 0, 0, 0, 0, 0, (IRQn_Type)0, 0, 0, 0, 0 },
	{ SPI1, &RCC->APB2ENR,  RCC_APB2ENR_SPI1EN,  DMA1_Stream0, DMA1_Stream1, DMA1_Stream0_IRQn, DMA_REQUEST_SPI1_RX, DMA_REQUEST_SPI1_TX, 0, 1 },
	{ SPI2, &RCC->APB1LENR, RCC_APB1LENR_SPI2EN, DMA1_Stream2, DMA1_Stream3, DMA1_Stream2_IRQn, DMA_REQUEST_SPI2_RX, DMA_REQUEST_SPI2_TX, 2, 3 },
	{ SPI3, &RCC->APB1LENR, RCC_APB1LENR_SPI3EN, DMA1_Stream4, DMA1_Stream5, DMA1_Stream4_IRQn, DMA_REQUEST_SPI3_RX, DMA_REQUEST_SPI3_TX, 4, 5 },
	{ SPI4, &RCC->APB2ENR,  RCC_APB2ENR_SPI4EN,  DMA1_Stream6, DMA1_Stream7, DMA1_Stream6_IRQn, DMA_REQUEST_SPI4_RX, DMA_REQUEST_SPI4_TX, 6, 7 },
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
	pin_t cs_pin;
	spi_callback_t cb;
} spi_ctx_t;

static spi_ctx_t spi_ctx[5];
__attribute__((section(".axi_ram"))) static uint8_t dummy_tx = 0xFF;
__attribute__((section(".axi_ram"))) static uint8_t dummy_rx;

static inline void dma1_clear_flags(uint8_t stream_idx)
{
	static const uint8_t bit_offset[4] = { 0, 6, 16, 22 };
	uint32_t mask = 0x3DUL << bit_offset[stream_idx & 3U];
	if (stream_idx < 4U)
		DMA1->LIFCR = mask;
	else
		DMA1->HIFCR = mask;
}

static inline int is_dma_accessible(const void* ptr, uint32_t len)
{
	if (!ptr || len == 0)
		return 1;
	uintptr_t addr = (uintptr_t)ptr;
	if (addr >= 0x20000000UL && addr < 0x24000000UL)
		return 0;
	return 1;
}

static void spi_dcache_clean(const void* addr, uint32_t len)
{
	if (!addr || len == 0 || !(SCB->CCR & SCB_CCR_DC_Msk))
		return;
	uintptr_t start = (uintptr_t)addr & ~31UL;
	uintptr_t end = ((uintptr_t)addr + len + 31UL) & ~31UL;
	SCB_CleanDCache_by_Addr((uint32_t*)start, (int32_t)(end - start));
}

static void spi_dcache_invalidate(void* addr, uint32_t len)
{
	if (!addr || len == 0 || !(SCB->CCR & SCB_CCR_DC_Msk))
		return;
	uintptr_t start = (uintptr_t)addr & ~31UL;
	uintptr_t end = ((uintptr_t)addr + len + 31UL) & ~31UL;
	SCB_InvalidateDCache_by_Addr((uint32_t*)start, (int32_t)(end - start));
}

static void spi_dcache_clean_invalidate(void* addr, uint32_t len)
{
	if (!addr || len == 0 || !(SCB->CCR & SCB_CCR_DC_Msk))
		return;
	uintptr_t start = (uintptr_t)addr & ~31UL;
	uintptr_t end = ((uintptr_t)addr + len + 31UL) & ~31UL;
	SCB_CleanInvalidateDCache_by_Addr((uint32_t*)start, (int32_t)(end - start));
}

static void spi_start_dma_phase(int port, const void *tx, void *rx, uint32_t len)
{
	const spi_hw_desc_t *hw = &spi_hw[port];
	SPI_TypeDef *spi = hw->spi;
	DMA_Stream_TypeDef *s_rx = hw->dma_rx;
	DMA_Stream_TypeDef *s_tx = hw->dma_tx;

	s_rx->CR = 0;
	s_tx->CR = 0;
	while ((s_rx->CR & DMA_SxCR_EN) || (s_tx->CR & DMA_SxCR_EN));
	s_rx->FCR = 0;
	s_tx->FCR = 0;

	spi->CR1 = SPI_CR1_SSI;
	spi->CFG1 &= ~(SPI_CFG1_TXDMAEN | SPI_CFG1_RXDMAEN);
	spi->CR2 = (len & SPI_CR2_TSIZE_Msk);
	spi->IFCR = 0xFFFFFFFFUL;

	dma1_clear_flags(hw->dma_rx_stream_idx);
	dma1_clear_flags(hw->dma_tx_stream_idx);

	s_rx->PAR = (uint32_t)&spi->RXDR;
	if (rx != 0)
	{
		spi_dcache_clean_invalidate(rx, len);
		s_rx->M0AR = (uint32_t)rx;
		s_rx->CR = DMA_SxCR_MINC | DMA_SxCR_TCIE | DMA_SxCR_PL_1;
	}
	else
	{
		s_rx->M0AR = (uint32_t)&dummy_rx;
		s_rx->CR = DMA_SxCR_TCIE | DMA_SxCR_PL_1;
	}
	s_rx->NDTR = len;

	s_tx->PAR = (uint32_t)&spi->TXDR;
	if (tx != 0)
	{
		spi_dcache_clean(tx, len);
		s_tx->M0AR = (uint32_t)tx;
		s_tx->CR = DMA_SxCR_DIR_0 | DMA_SxCR_MINC | DMA_SxCR_PL_0;
	}
	else
	{
		dummy_tx = 0xFF;
		spi_dcache_clean(&dummy_tx, 1);
		s_tx->M0AR = (uint32_t)&dummy_tx;
		s_tx->CR = DMA_SxCR_DIR_0 | DMA_SxCR_PL_0;
	}
	s_tx->NDTR = len;

	spi->CFG1 |= SPI_CFG1_RXDMAEN | SPI_CFG1_TXDMAEN;
	spi->CR1 = SPI_CR1_SSI | SPI_CR1_SPE;

	s_rx->CR |= DMA_SxCR_EN;
	s_tx->CR |= DMA_SxCR_EN;

	spi->CR1 = SPI_CR1_SSI | SPI_CR1_SPE | SPI_CR1_CSTART;
}

static void spi_dma_rx_irq(int port)
{
	const spi_hw_desc_t *hw = &spi_hw[port];
	spi_ctx_t *ctx = &spi_ctx[port];
	SPI_TypeDef *spi = hw->spi;

	dma1_clear_flags(hw->dma_rx_stream_idx);
	dma1_clear_flags(hw->dma_tx_stream_idx);

	/* Wait for the end of the current transfer (with timeout) */
	uint32_t timeout = 1000000UL;
	while (!(spi->SR & SPI_SR_EOT) && --timeout);

	spi->CR1 = SPI_CR1_SSI;
	spi->CFG1 &= ~(SPI_CFG1_TXDMAEN | SPI_CFG1_RXDMAEN);
	spi->IFCR = 0xFFFFFFFFUL;

	if (ctx->state == SPI_STATE_DMA_TX && ctx->rx_buf != 0 && ctx->rx_len > 0)
	{
		ctx->state = SPI_STATE_DMA_RX;
		spi_start_dma_phase(port, 0, ctx->rx_buf, ctx->rx_len);
		return;
	}

	if (ctx->state == SPI_STATE_DMA_RX && ctx->rx_buf != 0)
	{
		spi_dcache_invalidate(ctx->rx_buf, ctx->rx_len);
	}

	if (ctx->cs_pin != PIN_NONE)
		pin_high(ctx->cs_pin);

	spi_callback_t cb = ctx->cb;
	ctx->state = SPI_STATE_IDLE;

	if (cb != 0)
		cb();
}

void DMA1_Stream0_IRQHandler(void) { spi_dma_rx_irq(1); }
void DMA1_Stream2_IRQHandler(void) { spi_dma_rx_irq(2); }
void DMA1_Stream4_IRQHandler(void) { spi_dma_rx_irq(3); }
void DMA1_Stream6_IRQHandler(void) { spi_dma_rx_irq(4); }

void spi_open(int port, uint32_t speed_hz, int msb_first)
{
	if (port < 1 || port > 4 || speed_hz == 0)
		return;

	const spi_hw_desc_t* hw = &spi_hw[port];
	SPI_TypeDef* spi = hw->spi;

	RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
	(void)RCC->AHB1ENR;

	uint32_t src_clk = (uint32_t)perclk;
	if (port <= 3)
	{
		RCC->CR |= RCC_CR_HSION;
		while ((RCC->CR & RCC_CR_HSIRDY) == 0U);

#ifdef STM32H7B0xx
		RCC->CDCCIPR &= ~RCC_CDCCIPR_CKPERSEL; // CKPERSEL = HSI (64 MHz)
		RCC->CDCCIP1R = (RCC->CDCCIP1R & ~RCC_CDCCIP1R_SPI123SEL)
		              | (4UL << RCC_CDCCIP1R_SPI123SEL_Pos); // SPI123SEL = PER_CK
#else
		RCC->D1CCIPR  = (RCC->D1CCIPR & ~RCC_D1CCIPR_CKPERSEL); // CKPERSEL = HSI (64 MHz)
		RCC->D2CCIP1R = (RCC->D2CCIP1R & ~RCC_D2CCIP1R_SPI123SEL)
		              | (4UL << RCC_D2CCIP1R_SPI123SEL_Pos); // SPI123SEL = PER_CK
#endif
	}
	else
	{
		src_clk = (uint32_t)apb2clk;
	}

	*hw->rcc_reg |= hw->rcc_mask;
	(void)*hw->rcc_reg;

	spi->CR1 = SPI_CR1_SSI;
	spi->CFG1 = 0;
	spi->CFG2 = 0;

	uint32_t mbr = 0;
	uint32_t div = 2;
	while (mbr < 7 && (src_clk / div) > speed_hz)
	{
		mbr++;
		div <<= 1;
	}

	spi->CFG1 = (7UL << SPI_CFG1_DSIZE_Pos) | (mbr << SPI_CFG1_MBR_Pos);

	uint32_t cfg2 = SPI_CFG2_MASTER | SPI_CFG2_SSM | SPI_CFG2_AFCNTR;
	if (!msb_first)
		cfg2 |= SPI_CFG2_LSBFRST;
	spi->CFG2 = cfg2;

	spi->CR1 = SPI_CR1_SSI;

	DMAMUX1_Channel0[hw->dma_rx_stream_idx].CCR = hw->dmamux_rx_req;
	DMAMUX1_Channel0[hw->dma_tx_stream_idx].CCR = hw->dmamux_tx_req;

	spi_ctx[port].state = SPI_STATE_IDLE;

	NVIC_EnableIRQ(hw->dma_rx_irqn);
}

void spi_close(int port)
{
	if (port < 1 || port > 4)
		return;
	NVIC_DisableIRQ(spi_hw[port].dma_rx_irqn);
	spi_hw[port].spi->CR1 = SPI_CR1_SSI;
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
	if (len == 0)
		return;

	spi->CR1 = SPI_CR1_SSI;
	spi->CFG1 &= ~(SPI_CFG1_TXDMAEN | SPI_CFG1_RXDMAEN);
	spi->CR2 = (len & SPI_CR2_TSIZE_Msk);
	spi->IFCR = 0xFFFFFFFFUL;

	spi->CR1 = SPI_CR1_SSI | SPI_CR1_SPE;
	spi->CR1 = SPI_CR1_SSI | SPI_CR1_SPE | SPI_CR1_CSTART;

	for (uint32_t i = 0; i < len; i++)
	{
		while (!(spi->SR & SPI_SR_TXP));
		*(volatile uint8_t*)&spi->TXDR = tx ? tx[i] : 0xFF;

		while (!(spi->SR & SPI_SR_RXP));
		uint8_t b = *(volatile uint8_t*)&spi->RXDR;
		if (rx)
			rx[i] = b;
	}

	while (!(spi->SR & SPI_SR_EOT));
	spi->IFCR = SPI_IFCR_EOTC | SPI_IFCR_TXTFC;
	spi->CR1 = SPI_CR1_SSI;
}

void spi_transfer(int port,
	pin_t cs_pin,
	const void* tx_buf, uint32_t tx_len,
	void* rx_buf, uint32_t rx_len,
	spi_callback_t cb)
{
	if (port < 1 || port > 4)
		return;

	while (spi_ctx[port].state != SPI_STATE_IDLE);

	uint32_t total_len = (tx_buf ? tx_len : 0) + (rx_buf ? rx_len : 0);
	if (total_len == 0)
	{
		if (cb) cb();
		return;
	}

	if (cs_pin != PIN_NONE)
		pin_low(cs_pin);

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

		if (cs_pin != PIN_NONE)
			pin_high(cs_pin);
		if (cb)
			cb();

		return;
	}

	spi_ctx_t* ctx = &spi_ctx[port];
	ctx->tx_buf = (const uint8_t*)tx_buf;
	ctx->tx_len = tx_buf ? tx_len : 0;
	ctx->rx_buf = (uint8_t*)rx_buf;
	ctx->rx_len = rx_buf ? rx_len : 0;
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
		while (ctx->state != SPI_STATE_IDLE);
}
