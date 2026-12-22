#if defined(STM32F40_41xxx) || defined(STM32F429_439xx)

#include <stdint.h>
#include "board.h"

#define HSI_FREQ	16000000

int sysclk = HSI_FREQ;
int ahbclk = HSI_FREQ;
int apb1clk = HSI_FREQ;
int apb2clk = HSI_FREQ;
int apb3clk = 0;
int apb4clk = 0;
int apb1timclk = HSI_FREQ;
int apb2timclk = HSI_FREQ;
int adcclk = HSI_FREQ / 2;
int usbclk = 0;
int ltdcclk = 0;
int sdramclk = 0;
int perclk = 0;
int i2cclk = HSI_FREQ;
int canclk = HSI_FREQ;
int xtal_hz = 0;

void rcc_high_performance(int xtal_freq)
{
	if (xtal_freq >= 1000000)
		xtal_freq /= 1000000;

	if (xtal_freq < 4 || xtal_freq > 26)
		xtal_freq = 8;

	xtal_hz = xtal_freq * 1000000;

	RCC->APB1ENR |= RCC_APB1ENR_PWREN;
	(void)RCC->APB1ENR;
	PWR->CR |= PWR_CR_VOS;

	RCC->CR |= RCC_CR_HSION;
	while ((RCC->CR & RCC_CR_HSIRDY) == 0U);

	RCC->CR |= RCC_CR_HSEON;
	while ((RCC->CR & RCC_CR_HSERDY) == 0U);

	FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY)
	           | FLASH_ACR_LATENCY_5WS
	           | FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;
	while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_5WS);

	RCC->CFGR = RCC_CFGR_HPRE_DIV1
	          | RCC_CFGR_PPRE1_DIV4
	          | RCC_CFGR_PPRE2_DIV2;

	/* M = xtal MHz (1 MHz VCO input), N = 336, P = 2 -> 168 MHz, Q = 7 -> 48 MHz */
	RCC->PLLCFGR = RCC_PLLCFGR_PLLSRC_HSE
	             | (uint32_t)xtal_freq
	             | (336UL << 6)
	             | (7UL << 24);

	RCC->CR |= RCC_CR_PLLON;
	while ((RCC->CR & RCC_CR_PLLRDY) == 0U);

#ifdef STM32F429_439xx
	/* PLLSAI: N = 336, R = 7 -> 48 MHz LTDC pixel clock */
	RCC->PLLSAICFGR = (7UL << 28) | (15UL << 24) | (336UL << 6);
	RCC->CR |= RCC_CR_PLLSAION;
	while ((RCC->CR & RCC_CR_PLLSAIRDY) == 0U);
#endif

	RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
	while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

	sysclk = 168000000;
	ahbclk = sysclk;
	apb1clk = sysclk / 4;
	apb2clk = sysclk / 2;
	apb1timclk = apb1clk * 2;
	apb2timclk = apb2clk * 2;
	adcclk = apb2clk / 4;
	usbclk = 48000000;
	i2cclk = apb1clk;
	canclk = apb1clk;
#ifdef STM32F429_439xx
	ltdcclk = 48000000;
	sdramclk = ahbclk / 4;
#endif

	clock_changed();
}

#endif
