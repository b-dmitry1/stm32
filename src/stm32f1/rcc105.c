#ifdef STM32F10X_CL

#include <stdint.h>
#include "board.h"

#define HSI_FREQ	8000000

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
	int timeout = 1000000;
	int pll_in_mhz = 8;
	int mul = 9;

	if (xtal_freq >= 1000000)
		xtal_freq /= 1000000;

	xtal_hz = xtal_freq * 1000000;

	RCC->APB1ENR |= RCC_APB1ENR_PWREN | RCC_APB1ENR_BKPEN;
	(void)RCC->APB1ENR;

	RCC->CR |= RCC_CR_HSEON;
	while ((RCC->CR & RCC_CR_HSERDY) == 0U);

	FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;
	while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_2);

	uint32_t cfgr = RCC_CFGR_HPRE_DIV1
	              | RCC_CFGR_PPRE2_DIV1
	              | RCC_CFGR_PPRE1_DIV2
	              | RCC_CFGR_ADCPRE_DIV6
	              | RCC_CFGR_PLLSRC;

	if (xtal_freq == 25)
	{
		RCC->CFGR2 = RCC_CFGR2_PREDIV2_DIV5
		           | RCC_CFGR2_PLL2MUL8
		           | RCC_CFGR2_PREDIV1SRC_PLL2
		           | RCC_CFGR2_PREDIV1_DIV5;
		RCC->CR |= RCC_CR_PLL2ON;
		while ((RCC->CR & RCC_CR_PLL2RDY) == 0U);
		cfgr |= RCC_CFGR_PLLMULL9;
	}
	else if (xtal_freq == 12)
	{
		RCC->CFGR2 = RCC_CFGR2_PREDIV1SRC_HSE | RCC_CFGR2_PREDIV1_DIV1;
		cfgr |= RCC_CFGR_PLLMULL6;
		pll_in_mhz = 12;
		mul = 6;
	}
	else
	{
		if (xtal_freq != 16)
		{
			xtal_freq = 8;
			xtal_hz = 8000000;
		}
		RCC->CFGR2 = RCC_CFGR2_PREDIV1SRC_HSE
		           | ((xtal_freq == 16) ? RCC_CFGR2_PREDIV1_DIV2 : RCC_CFGR2_PREDIV1_DIV1);
		cfgr |= RCC_CFGR_PLLMULL9;
		pll_in_mhz = 8;
	}

	RCC->CFGR = cfgr;

	RCC->CR |= RCC_CR_PLLON;
	while ((RCC->CR & RCC_CR_PLLRDY) == 0U);

	RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
	while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

	PWR->CR |= PWR_CR_DBP;
	while ((PWR->CR & PWR_CR_DBP) == 0U);

	RCC->BDCR |= RCC_BDCR_LSEON;
	while ((RCC->BDCR & RCC_BDCR_LSERDY) == 0U && timeout --> 0);

	sysclk = pll_in_mhz * 1000000 * mul;
	ahbclk = sysclk;
	apb1clk = sysclk / 2;
	apb2clk = sysclk;
	apb1timclk = apb1clk * 2;
	apb2timclk = apb2clk;
	adcclk = apb2clk / 6;
	usbclk = 48000000;
	i2cclk = apb1clk;
	canclk = apb1clk;

	clock_changed();
}

#endif
