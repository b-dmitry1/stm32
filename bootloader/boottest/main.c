#include <stdio.h>
#include "board.h"

#define RXD1	PA10
#define TXD1	PA9

const char *version = "$AppInfo$1.02 [14.05.2009]";

int value = 12345;

void wait(void)
{
	for (volatile int w = 0; w < 1000000; w++);
}

int main(void)
{
#ifdef STM32F1
	pin_conf(TXD1, 0, PIN_MODE_AF, PIN_TYPE_PUSHPULL, PIN_PULL_FLOAT, PIN_SPEED_MEDIUM);
	pin_conf(RXD1, 0, PIN_MODE_INPUT, PIN_TYPE_PUSHPULL, PIN_PULL_UP, PIN_SPEED_MEDIUM);
#else
	pin_conf(TXD1, 7, PIN_MODE_AF, PIN_TYPE_PUSHPULL, PIN_PULL_FLOAT, PIN_SPEED_HIGH);
	pin_conf(RXD1, 7, PIN_MODE_AF, PIN_TYPE_PUSHPULL, PIN_PULL_UP, PIN_SPEED_HIGH);
#endif

	uart_open(1, 115200, 8, NOPARITY, ONESTOPBIT, NO485);

	// Disable I/O buffering
	setvbuf(stdin, NULL, _IONBF, 0);
	setvbuf(stdout, NULL, _IONBF, 0);
	setvbuf(stderr, NULL, _IONBF, 0);

	printf("\nTest app\n");

	// Print system clock values
	printf("\n\n\nCLK = %d, AHB = %d, APB1 = %d, APB2 = %d\n", sysclk, ahbclk, apb1clk, apb2clk);

	for (;;)
	{
		printf("%d\n", value++);

		wait();
	}
}
