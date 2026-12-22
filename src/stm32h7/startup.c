#include <stdint.h>
#include "board.h"

extern unsigned long _sidata;
extern unsigned long _sdata;
extern unsigned long _edata;
extern unsigned long _sbss;
extern unsigned long _ebss;

extern void (*__ctors_begin[])(void);
extern void (*__ctors_end[])(void);
extern void (*__preinit_array_start[])(void);
extern void (*__preinit_array_end[])(void);
extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);

extern int main(void);
extern void (* const vectors[])(void);

void *__dso_handle __attribute__((weak)) = 0;

void __attribute__((optimize("O0"))) Reset_Handler(void)
{
	unsigned long *src, *dst;
	void (**ctor)(void);

	/* Run* -> Run mode */
	PWR->CR3 |= PWR_CR3_LDOEN;
	while (!(PWR->CSR1 & PWR_CSR1_ACTVOSRDY));

	RCC->APB4ENR |= RCC_APB4ENR_SYSCFGEN;

	/* Turn on the FPU (CP10, CP11) */
	SCB->CPACR |= (0xFUL << 20);
	__DSB();
	__ISB();

	SCB->VTOR = (unsigned long)vectors;

#ifdef STM32H7B0xx
	RCC->AHB2ENR |= RCC_AHB2ENR_AHBSRAM1EN | RCC_AHB2ENR_AHBSRAM2EN;
	RCC->AHB3LPENR |= RCC_AHB3LPENR_AXISRAM2LPEN | RCC_AHB3LPENR_AXISRAM3LPEN;
	RCC->AHB4ENR |= RCC_AHB4ENR_SRDSRAMEN | RCC_AHB4ENR_BKPRAMEN;
#else
	RCC->AHB2ENR |= RCC_AHB2ENR_SRAM1EN | RCC_AHB2ENR_SRAM2EN | RCC_AHB2ENR_SRAM3EN;
#endif
	(void)RCC->AHB4ENR;

	for (src = &_sidata, dst = &_sdata; dst < &_edata; )
	{
		*(dst++) = *(src++);
	}

	for (dst = &_sbss; dst < &_ebss; )
	{
		*(dst++) = 0;
	}

	SCB_EnableICache();
	SCB_EnableDCache();

	for (ctor = __preinit_array_start; ctor < __preinit_array_end; ++ctor)
	{
		(*ctor)();
	}

	for (ctor = __init_array_start; ctor < __init_array_end; ++ctor)
	{
		(*ctor)();
	}

	board_init();
	main();

	for (;;);
}
