#ifdef STM32H7B0xx

#include <stdint.h>
#include <string.h>
#include "board.h"

#define HSI_FREQ	64000000

int sysclk = HSI_FREQ;
int ahbclk = HSI_FREQ;
int apb1clk = HSI_FREQ;
int apb2clk = HSI_FREQ;
int apb3clk = HSI_FREQ;
int apb4clk = HSI_FREQ;
int apb1timclk = HSI_FREQ;
int apb2timclk = HSI_FREQ;
int adcclk = HSI_FREQ / 4;
int usbclk = 0;
int ltdcclk = 0;
int sdramclk = HSI_FREQ / 4;
int perclk = HSI_FREQ;
int i2cclk = HSI_FREQ;
int canclk = 0;
int xtal_hz = 0;

void rcc_high_performance(int xtal_freq)
{
	unsigned int m1, m3, n1, n3, rge1, rge3;

	xtal_hz = (xtal_freq >= 1000000) ? xtal_freq : xtal_freq * 1000000;

	if (xtal_freq >= 1000000) xtal_freq /= 1000000;

	if (xtal_freq == 25)
	{
		m1 = 5U;  n1 = 112U; rge1 = 2U; // 25 / 5 = 5 MHz (4-8 MHz range)
		m3 = 25U; n3 = 336U; rge3 = 0U; // 25 / 25 = 1 MHz (1-2 MHz range)
	}
	else
	{
		m1 = ((unsigned int)xtal_freq) >> 1U;
		m3 = m1;
		n1 = 280U; // 2 MHz * 280 = 560 MHz -> /2 = 280 MHz
		n3 = 168U; // 2 MHz * 168 = 336 MHz -> Q3(/7) = 48 MHz, R3(/12) = 28 MHz
		rge1 = 1U; // 2-4 MHz range
		rge3 = 1U;
	}

	PWR->SRDCR |= PWR_SRDCR_VOS;
	while ((PWR->SRDCR & PWR_SRDCR_VOSRDY) == 0U);

	RCC->CR |= RCC_CR_HSEON;
	while ((RCC->CR & RCC_CR_HSERDY) == 0U);

	FLASH->ACR = (FLASH->ACR & ~(FLASH_ACR_LATENCY | FLASH_ACR_WRHIGHFREQ))
		| FLASH_ACR_LATENCY_6WS
		| (3UL << FLASH_ACR_WRHIGHFREQ_Pos);
	while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_6WS);

	RCC->PLLCKSELR = RCC_PLLCKSELR_PLLSRC_HSE
		| (m1 << RCC_PLLCKSELR_DIVM1_Pos)
		| (1UL << RCC_PLLCKSELR_DIVM2_Pos)
		| (m3 << RCC_PLLCKSELR_DIVM3_Pos);

	RCC->PLLCFGR = (rge1 << RCC_PLLCFGR_PLL1RGE_Pos) | RCC_PLLCFGR_DIVP1EN

		| (rge3 << RCC_PLLCFGR_PLL3RGE_Pos) | RCC_PLLCFGR_DIVQ3EN | RCC_PLLCFGR_DIVR3EN;

	RCC->PLL1DIVR = ((n1 - 1U) << RCC_PLL1DIVR_N1_Pos)
		| ((2UL - 1U) << RCC_PLL1DIVR_P1_Pos)
		| ((2UL - 1U) << RCC_PLL1DIVR_Q1_Pos)
		| ((2UL - 1U) << RCC_PLL1DIVR_R1_Pos);

	RCC->PLL3DIVR = ((n3 - 1U) << RCC_PLL3DIVR_N3_Pos)
		| ((2UL - 1U) << RCC_PLL3DIVR_P3_Pos)
		| ((7UL - 1U) << RCC_PLL3DIVR_Q3_Pos)   // USB
		| ((12UL - 1U) << RCC_PLL3DIVR_R3_Pos); // Pixel clock

	RCC->CR |= RCC_CR_PLL1ON | RCC_CR_PLL3ON;
	while ((RCC->CR & (RCC_CR_PLL1RDY | RCC_CR_PLL3RDY)) != (RCC_CR_PLL1RDY | RCC_CR_PLL3RDY));

	RCC->CDCFGR1 = RCC_CDCFGR1_HPRE_DIV1
		| RCC_CDCFGR1_CDPPRE_DIV2
		| RCC_CDCFGR1_CDCPRE_DIV1;

	RCC->CDCFGR2 = RCC_CDCFGR2_CDPPRE1_DIV2
		| RCC_CDCFGR2_CDPPRE2_DIV2;

	RCC->SRDCFGR = RCC_SRDCFGR_SRDPPRE_DIV2;

	RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL1;
	while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL1);

	RCC->CDCCIP2R = (RCC->CDCCIP2R & ~RCC_CDCCIP2R_USBSEL) | (2UL << RCC_CDCCIP2R_USBSEL_Pos);

	RCC->CR |= RCC_CR_CSION;
	while ((RCC->CR & RCC_CR_CSIRDY) == 0U);
	SYSCFG->CCCSR |= SYSCFG_CCCSR_EN;
	while ((SYSCFG->CCCSR & SYSCFG_CCCSR_READY) == 0U);

	PWR->CR1 |= PWR_CR1_DBP;
	while ((PWR->CR1 & PWR_CR1_DBP) == 0U);

	RCC->BDCR |= RCC_BDCR_LSEON;
	while ((RCC->BDCR & RCC_BDCR_LSERDY) == 0U);

	sysclk = 280000000;
	ahbclk = sysclk;
	apb1clk = sysclk / 2;
	apb2clk = sysclk / 2;
	apb3clk = sysclk / 2;
	apb4clk = sysclk / 2;
	apb1timclk = apb1clk * 2; // 280 MHz
	apb2timclk = apb2clk * 2; // 280 MHz
	perclk = HSI_FREQ;        // 64 MHz per_ck (HSI)
	adcclk = perclk / 4;      // 16 MHz
	i2cclk = HSI_FREQ;        // 64 MHz HSI
	usbclk = 48000000;        // PLL3Q
	ltdcclk = 28000000;       // PLL3R
	canclk = xtal_hz;         // FDCAN kernel = HSE
	sdramclk = ahbclk / 4;    // SDCLK = HCLK / 4

	clock_changed();
}

#endif
