#if defined(STM32H743xx) || defined(STM32H750xx)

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
		m1 = 5U;  n1 = 160U; rge1 = 2U; // 25 / 5 = 5 MHz (4-8 MHz range) -> * 160 = 800 MHz -> /2 = 400 MHz
		m3 = 25U; n3 = 336U; rge3 = 0U; // 25 / 25 = 1 MHz (1-2 MHz range) -> * 336 = 336 MHz -> Q3(/7) = 48 MHz, R3(/12) = 28 MHz
	}
	else
	{
		m1 = ((unsigned int)xtal_freq) >> 1U;
		m3 = m1;
		n1 = 400U; // 2 MHz * 400 = 800 MHz -> /2 = 400 MHz
		n3 = 168U; // 2 MHz * 168 = 336 MHz -> Q3(/7) = 48 MHz, R3(/12) = 28 MHz
		rge1 = 1U; // 2-4 MHz range
		rge3 = 1U;
	}

	PWR->D3CR = (PWR->D3CR & ~PWR_D3CR_VOS) | (2UL << PWR_D3CR_VOS_Pos); // VOS1 (Scale 1)
	while ((PWR->D3CR & PWR_D3CR_VOSRDY) == 0U);

	RCC->CR |= RCC_CR_HSEON;
	while ((RCC->CR & RCC_CR_HSERDY) == 0U);

	FLASH->ACR = (FLASH->ACR & ~(FLASH_ACR_LATENCY | FLASH_ACR_WRHIGHFREQ))
		| FLASH_ACR_LATENCY_2WS
		| (2UL << FLASH_ACR_WRHIGHFREQ_Pos);
	while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_2WS);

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
		| ((7UL - 1U) << RCC_PLL3DIVR_Q3_Pos)   // USB: 336 / 7 = 48 MHz
		| ((12UL - 1U) << RCC_PLL3DIVR_R3_Pos); // Pixel clock (LTDC): 336 / 12 = 28 MHz

	RCC->CR |= RCC_CR_PLL1ON | RCC_CR_PLL3ON;
	while ((RCC->CR & (RCC_CR_PLL1RDY | RCC_CR_PLL3RDY)) != (RCC_CR_PLL1RDY | RCC_CR_PLL3RDY));

	RCC->D1CFGR = RCC_D1CFGR_HPRE_DIV2
		| RCC_D1CFGR_D1PPRE_DIV2
		| RCC_D1CFGR_D1CPRE_DIV1;

	RCC->D2CFGR = RCC_D2CFGR_D2PPRE1_DIV2
		| RCC_D2CFGR_D2PPRE2_DIV2;

	RCC->D3CFGR = RCC_D3CFGR_D3PPRE_DIV2;

	RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL1;
	while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL1);

	RCC->D2CCIP2R = (RCC->D2CCIP2R & ~RCC_D2CCIP2R_USBSEL) | (2UL << RCC_D2CCIP2R_USBSEL_Pos);

	RCC->CR |= RCC_CR_CSION;
	while ((RCC->CR & RCC_CR_CSIRDY) == 0U);
	SYSCFG->CCCSR |= SYSCFG_CCCSR_EN;
	while ((SYSCFG->CCCSR & SYSCFG_CCCSR_READY) == 0U);

	PWR->CR1 |= PWR_CR1_DBP;
	while ((PWR->CR1 & PWR_CR1_DBP) == 0U);

	RCC->BDCR |= RCC_BDCR_LSEON;
	while ((RCC->BDCR & RCC_BDCR_LSERDY) == 0U);

	sysclk = 400000000;
	ahbclk = sysclk / 2;  // 200 MHz
	apb1clk = ahbclk / 2; // 100 MHz
	apb2clk = ahbclk / 2; // 100 MHz
	apb3clk = ahbclk / 2; // 100 MHz
	apb4clk = ahbclk / 2; // 100 MHz
	apb1timclk = apb1clk * 2; // 200 MHz
	apb2timclk = apb2clk * 2; // 200 MHz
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
