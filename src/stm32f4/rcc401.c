#ifdef STM32F401xx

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
	           | FLASH_ACR_LATENCY_2WS
	           | FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;
	while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_2WS);

	RCC->CFGR = RCC_CFGR_HPRE_DIV1
	          | RCC_CFGR_PPRE1_DIV2
	          | RCC_CFGR_PPRE2_DIV1;

	/* M = xtal MHz (1 MHz VCO input), N = 336, P = 4 -> 84 MHz, Q = 7 -> 48 MHz */
	RCC->PLLCFGR = RCC_PLLCFGR_PLLSRC_HSE
	             | (uint32_t)xtal_freq
	             | (336UL << 6)
	             | (1UL << 16)
	             | (7UL << 24);

	RCC->CR |= RCC_CR_PLLON;
	while ((RCC->CR & RCC_CR_PLLRDY) == 0U);

	RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
	while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

	sysclk = 84000000;
	ahbclk = sysclk;
	apb1clk = sysclk / 2;
	apb2clk = sysclk;
	apb1timclk = apb1clk * 2;
	apb2timclk = apb2clk;
	adcclk = apb2clk / 4;
	usbclk = 48000000;
	i2cclk = apb1clk;
	canclk = apb1clk;

	clock_changed();
}

#endif
