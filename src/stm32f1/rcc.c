#include <stdint.h>
#include "board.h"

#define HSI_FREQ	8000000

int sysclk = HSI_FREQ;
int ahbclk = HSI_FREQ;
int apb1clk = HSI_FREQ;
int apb2clk = HSI_FREQ;

void rcc_high_performance(int xtal_freq)
{
	int timeout = 1000000;

	if (xtal_freq >= 1000000) xtal_freq /= 1000000;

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

#ifdef STM32F10X_CL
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
	}
	else if (xtal_freq == 16)
	{
		RCC->CFGR2 = RCC_CFGR2_PREDIV1SRC_HSE | RCC_CFGR2_PREDIV1_DIV2;
		cfgr |= RCC_CFGR_PLLMULL9;
	}
	else
	{
		RCC->CFGR2 = RCC_CFGR2_PREDIV1SRC_HSE | RCC_CFGR2_PREDIV1_DIV1;
		cfgr |= RCC_CFGR_PLLMULL9;
	}
#else
	if (xtal_freq == 16)
	{
		cfgr |= RCC_CFGR_PLLXTPRE | RCC_CFGR_PLLMULL9;
	}
	else if (xtal_freq == 12)
	{
		cfgr |= RCC_CFGR_PLLMULL6;
	}
	else
	{
		cfgr |= RCC_CFGR_PLLMULL9;
	}
#endif

	RCC->CFGR = cfgr;

	RCC->CR |= RCC_CR_PLLON;
	while ((RCC->CR & RCC_CR_PLLRDY) == 0U);

	RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
	while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

	PWR->CR |= PWR_CR_DBP;
	while ((PWR->CR & PWR_CR_DBP) == 0U);

	RCC->BDCR |= RCC_BDCR_LSEON;
	while ((RCC->BDCR & RCC_BDCR_LSERDY) == 0U && timeout --> 0);

	sysclk = 72000000;
	ahbclk = sysclk;
	apb1clk = sysclk / 2;
	apb2clk = sysclk;
}
