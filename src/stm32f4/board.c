#include <string.h>
#include "board.h"

volatile int ticks = 0;

void WEAK tick_func(void)
{
}

void timer4_func(void)
{
	ticks++;
	tick_func();
}

void WEAK msleep(int ms)
{
	int t, cycles, limit;

	limit = sysclk / 5000;
	if (limit < 10000)
		limit = 10000;

	while (ms --> 0)
	{
		t = ticks;
		/* Add a timeout to prevent hangs if Timer 4 is stopped */
		for (cycles = 0; cycles < limit && t == ticks; cycles++);
	}
}

int get_tick_count(void)
{
	return ticks;
}

void board_init(void)
{
#if !defined(STM32F401xx)
	RCC->AHB1ENR |= RCC_AHB1ENR_CCMDATARAMEN;
#endif

	RCC->APB1ENR |= RCC_APB1ENR_PWREN;

	// SYSCFG
	RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;

	// Prefetcher and caches
	FLASH->ACR |= FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;
	
	// Compensation Cell
	SYSCFG->CMPCR |= SYSCFG_CMPCR_CMP_PD;
	while (!(SYSCFG->CMPCR & SYSCFG_CMPCR_READY));
	
	memset((void *)uarts, 0, sizeof(uarts));

	/* Need Timer 4 to measure time intervals */
	/* SysTick can be used instead but it is reserved for RTOS */
	timer_init_periodic_ns(4, TIMER_PERIOD_MS(1), timer4_func);
}

void clock_changed(void)
{
	// Reprogram system timer
	timer_init_periodic_ns(4, TIMER_PERIOD_MS(1), timer4_func);
}
