#include <stdio.h>
#include "board.h"
#include "can.h"

#define RXD1	PORTA, 10
#define TXD1	PORTA, 9

// Called from interrupt
void can_rx_callback(int port, const can_msg_t *msg)
{
	if (msg->id == 0x123)
	{
	}
}

int main(void)
{
	can_msg_t msg;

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


	pin_conf(PORTD, 0, 9, PIN_MODE_AF, PIN_TYPE_PUSHPULL, PIN_PULL_UP, PIN_SPEED_HIGH);
	pin_conf(PORTD, 1, 9, PIN_MODE_AF, PIN_TYPE_PUSHPULL, PIN_PULL_FLOAT, PIN_SPEED_HIGH);
	can_open(1, 125000);

	can_msg_t tx = { .id = 0x101, .dlc = 4, .data = { 0xDE, 0xAD, 0xBE, 0xEF } };
	can_send(1, &tx);

	for (;;)
	{
		if (can_recv(1, &msg))
		{
			printf("CAN message from %lx: ", msg.id);
			for (int i = 0; i < msg.dlc; i++)
				printf("%.2X ", msg.data[i]);
			printf("\n");
		}
	}
}
