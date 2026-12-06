#include <stdio.h>
#include "board.h"
#include "adc.h"

#define RXD1	PORTA, 10
#define TXD1	PORTA, 9

int main(void)
{
	int raw, mv;
	rcc_high_performance(XTAL_8MHZ);

#ifdef STM32F1XX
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

	// Print system clock values
	printf("\n\n\nCLK = %d, AHB = %d, APB1 = %d, APB2 = %d\n", sysclk, ahbclk, apb1clk, apb2clk);

	pin_conf(PORTC, 2, 0, PIN_MODE_ANALOG, PIN_TYPE_PUSHPULL, PIN_PULL_FLOAT, PIN_SPEED_LOW);
	adc_open(1);

	for (;;)
	{
		raw = adc_read(1, 0);
		mv  = adc_read_mv(1, 0, 3300);

		printf("raw: %d, mv = %d\n", raw, mv);

		for (volatile int w = 0; w < 1000000; w++);

		adc_start(1, 0);
		while (!adc_poll(1, &raw))
		{
			// Do something
		}

		printf("poll raw: %d\n", raw);

		for (volatile int w = 0; w < 1000000; w++);
	}
}
