#ifndef UART_H
#define UART_H

#include <stdint.h>
#include "board.h"

#ifndef NUM_UARTS
#ifdef STM32H7B0xx
#define NUM_UARTS 10
#else
#define NUM_UARTS 8
#endif
#endif

#define ONESTOPBIT          0
#define HALFSTOPBIT         1
#define TWOSTOPBITS         2
#define ONE5STOPBITS        3

#define NOPARITY            0
#define ODDPARITY           1
#define EVENPARITY          2

#define NO485               -1, -1

typedef struct
{
	volatile unsigned char* rxbuf;
	int rxrp, rxwp, rxn, rxsize;
	volatile unsigned char* txbuf;
	int txrp, txwp, txn, txsize;
	int rs485_port, rs485_pin;
	USART_TypeDef* usart;
	int rxtimeout;
	int rxinterval;
	int txtimeout;
	int datamask;
	int goboot;
} uart_struct_t;

#ifdef __cplusplus
extern "C" {
#endif

extern volatile uart_struct_t uarts[NUM_UARTS];
extern int stdio_uart;

void select_stdio_uart(int port);
void uart_open(int port, unsigned long speed, int datasize, int parity, int stopbits, int rs485_port, int rs485_pin);
void uart_close(int port);
void uart_set_timeouts(int port, int rxtimeout, int rxinterval, int txtimeout);
void uart_send_byte(int port, unsigned char ch);
void uart_send(int port, const void* data, int size);
void uart_send_str(int port, const char* s);
void uart_send_ln(int port, const char* s);
void uart_send_int(int port, int value);
int uart_rx_count(int port);
int uart_blocking_recv_byte(int port);
int uart_recv_byte_timeout(int port, int timeout);
int uart_recv_byte(int port);
int uart_recv(int port, void* buffer, int count);

#ifdef __cplusplus
}
#endif

#endif
