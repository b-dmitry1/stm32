#include "config.h"

__attribute__ ((section(".stack")))
static unsigned char stack[STACK_SIZE];

#define WEAK __attribute__ ((weak))

void Default_Handler(void);

void Default_Handler(void)
{
	for (;;);
}
