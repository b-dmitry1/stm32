#include "uart.h"

#ifndef UART_DEFAULT_RX_SIZE
#define UART_DEFAULT_RX_SIZE 32
#endif
#ifndef UART_DEFAULT_TX_SIZE
#define UART_DEFAULT_TX_SIZE 32
#endif

#ifndef UART1_RX_SIZE
#define UART1_RX_SIZE UART_DEFAULT_RX_SIZE
#define UART1_TX_SIZE UART_DEFAULT_TX_SIZE
#endif
#ifndef UART2_RX_SIZE
#define UART2_RX_SIZE UART_DEFAULT_RX_SIZE
#define UART2_TX_SIZE UART_DEFAULT_TX_SIZE
#endif
#ifndef UART3_RX_SIZE
#define UART3_RX_SIZE UART_DEFAULT_RX_SIZE
#define UART3_TX_SIZE UART_DEFAULT_TX_SIZE
#endif
#ifndef UART4_RX_SIZE
#define UART4_RX_SIZE UART_DEFAULT_RX_SIZE
#define UART4_TX_SIZE UART_DEFAULT_TX_SIZE
#endif
#ifndef UART5_RX_SIZE
#define UART5_RX_SIZE UART_DEFAULT_RX_SIZE
#define UART5_TX_SIZE UART_DEFAULT_TX_SIZE
#endif
#ifndef UART6_RX_SIZE
#define UART6_RX_SIZE UART_DEFAULT_RX_SIZE
#define UART6_TX_SIZE UART_DEFAULT_TX_SIZE
#endif
#ifndef UART7_RX_SIZE
#define UART7_RX_SIZE UART_DEFAULT_RX_SIZE
#define UART7_TX_SIZE UART_DEFAULT_TX_SIZE
#endif
#ifndef UART8_RX_SIZE
#define UART8_RX_SIZE UART_DEFAULT_RX_SIZE
#define UART8_TX_SIZE UART_DEFAULT_TX_SIZE
#endif
#ifndef UART9_RX_SIZE
#define UART9_RX_SIZE UART_DEFAULT_RX_SIZE
#define UART9_TX_SIZE UART_DEFAULT_TX_SIZE
#endif
#ifndef UART10_RX_SIZE
#define UART10_RX_SIZE UART_DEFAULT_RX_SIZE
#define UART10_TX_SIZE UART_DEFAULT_TX_SIZE
#endif

static unsigned int uarts_open = 0;
static const char* hex = "0123456789ABCDEF";

volatile uart_struct_t uarts[NUM_UARTS];
int stdio_uart = 1;

#if NUM_UARTS >= 1
static volatile unsigned char uart1_rx[UART1_RX_SIZE];
static volatile unsigned char uart1_tx[UART1_TX_SIZE];
#endif
#if NUM_UARTS >= 2
static volatile unsigned char uart2_rx[UART2_RX_SIZE];
static volatile unsigned char uart2_tx[UART2_TX_SIZE];
#endif
#if NUM_UARTS >= 3
static volatile unsigned char uart3_rx[UART3_RX_SIZE];
static volatile unsigned char uart3_tx[UART3_TX_SIZE];
#endif
#if NUM_UARTS >= 4
static volatile unsigned char uart4_rx[UART4_RX_SIZE];
static volatile unsigned char uart4_tx[UART4_TX_SIZE];
#endif
#if NUM_UARTS >= 5
static volatile unsigned char uart5_rx[UART5_RX_SIZE];
static volatile unsigned char uart5_tx[UART5_TX_SIZE];
#endif
#if NUM_UARTS >= 6
static volatile unsigned char uart6_rx[UART6_RX_SIZE];
static volatile unsigned char uart6_tx[UART6_TX_SIZE];
#endif
#if NUM_UARTS >= 7
static volatile unsigned char uart7_rx[UART7_RX_SIZE];
static volatile unsigned char uart7_tx[UART7_TX_SIZE];
#endif
#if NUM_UARTS >= 8
static volatile unsigned char uart8_rx[UART8_RX_SIZE];
static volatile unsigned char uart8_tx[UART8_TX_SIZE];
#endif
#if defined(STM32H7B0xx) && (NUM_UARTS >= 9)
static volatile unsigned char uart9_rx[UART9_RX_SIZE];
static volatile unsigned char uart9_tx[UART9_TX_SIZE];
#endif
#if defined(STM32H7B0xx) && (NUM_UARTS >= 10)
static volatile unsigned char uart10_rx[UART10_RX_SIZE];
static volatile unsigned char uart10_tx[UART10_TX_SIZE];
#endif

typedef struct
{
	USART_TypeDef* usart;
	IRQn_Type irqn;
	volatile uint32_t* rcc_reg;
	uint32_t rcc_mask;
	int* bus_clk;
	volatile unsigned char* rxbuf;
	int rxsize;
	volatile unsigned char* txbuf;
	int txsize;
} uart_hw_desc_t;

static const uart_hw_desc_t uart_hw[] =
{
#if NUM_UARTS >= 1
	{ USART1,  USART1_IRQn,  &RCC->APB2ENR,  RCC_APB2ENR_USART1EN,  &apb2clk, uart1_rx,  sizeof(uart1_rx),  uart1_tx,  sizeof(uart1_tx)  },
#endif
#if NUM_UARTS >= 2
	{ USART2,  USART2_IRQn,  &RCC->APB1LENR, RCC_APB1LENR_USART2EN, &apb1clk, uart2_rx,  sizeof(uart2_rx),  uart2_tx,  sizeof(uart2_tx)  },
#endif
#if NUM_UARTS >= 3
	{ USART3,  USART3_IRQn,  &RCC->APB1LENR, RCC_APB1LENR_USART3EN, &apb1clk, uart3_rx,  sizeof(uart3_rx),  uart3_tx,  sizeof(uart3_tx)  },
#endif
#if NUM_UARTS >= 4
	{ UART4,   UART4_IRQn,   &RCC->APB1LENR, RCC_APB1LENR_UART4EN,  &apb1clk, uart4_rx,  sizeof(uart4_rx),  uart4_tx,  sizeof(uart4_tx)  },
#endif
#if NUM_UARTS >= 5
	{ UART5,   UART5_IRQn,   &RCC->APB1LENR, RCC_APB1LENR_UART5EN,  &apb1clk, uart5_rx,  sizeof(uart5_rx),  uart5_tx,  sizeof(uart5_tx)  },
#endif
#if NUM_UARTS >= 6
	{ USART6,  USART6_IRQn,  &RCC->APB2ENR,  RCC_APB2ENR_USART6EN,  &apb2clk, uart6_rx,  sizeof(uart6_rx),  uart6_tx,  sizeof(uart6_tx)  },
#endif
#if NUM_UARTS >= 7
	{ UART7,   UART7_IRQn,   &RCC->APB1LENR, RCC_APB1LENR_UART7EN,  &apb1clk, uart7_rx,  sizeof(uart7_rx),  uart7_tx,  sizeof(uart7_tx)  },
#endif
#if NUM_UARTS >= 8
	{ UART8,   UART8_IRQn,   &RCC->APB1LENR, RCC_APB1LENR_UART8EN,  &apb1clk, uart8_rx,  sizeof(uart8_rx),  uart8_tx,  sizeof(uart8_tx)  },
#endif
#if defined(STM32H7B0xx) && (NUM_UARTS >= 9)
	{ UART9,   UART9_IRQn,   &RCC->APB2ENR,  RCC_APB2ENR_UART9EN,   &apb2clk, uart9_rx,  sizeof(uart9_rx),  uart9_tx,  sizeof(uart9_tx)  },
#endif
#if defined(STM32H7B0xx) && (NUM_UARTS >= 10)
	{ USART10, USART10_IRQn, &RCC->APB2ENR,  RCC_APB2ENR_USART10EN, &apb2clk, uart10_rx, sizeof(uart10_rx), uart10_tx, sizeof(uart10_tx) },
#endif
};

#define MAX_SUPPORTED_UARTS ((int)(sizeof(uart_hw) / sizeof(uart_hw[0])))

static inline uint32_t uart_enter_critical(void)
{
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	return primask;
}

static inline void uart_exit_critical(uint32_t primask)
{
	if (!primask)
		__enable_irq();
}

void select_stdio_uart(int port)
{
	if (port >= 1 && port <= MAX_SUPPORTED_UARTS)
		stdio_uart = port;
}

static void uart_irq(int idx)
{
	if (idx >= MAX_SUPPORTED_UARTS)
		return;

	volatile uart_struct_t* u = &uarts[idx];
	USART_TypeDef* usart = u->usart;
	uint32_t sr = usart->ISR;
	unsigned char data;

	if (sr & (USART_ISR_ORE | USART_ISR_NE | USART_ISR_FE | USART_ISR_PE))
		usart->ICR = USART_ICR_ORECF | USART_ICR_NECF | USART_ICR_FECF | USART_ICR_PECF;

	if (sr & USART_ISR_RXNE_RXFNE)
	{
		data = (unsigned char)(usart->RDR & u->datamask);
		u->rxn++;
		while (u->rxn > u->rxsize)
		{
			u->rxrp++;
			if (u->rxrp >= u->rxsize)
				u->rxrp = 0;
			u->rxn--;
		}
#ifndef NO_GOBOOT
		switch (data)
		{
			case 'G': u->goboot = 1; break;
			case 'o': if ((u->goboot == 1) || (u->goboot == 3) || (u->goboot == 4)) u->goboot++; else u->goboot = 0; break;
			case 'B': if (u->goboot == 2) u->goboot++; else u->goboot = 0; break;
			case 't': if (u->goboot == 5) { NVIC_SystemReset(); } break;
			default: u->goboot = 0; break;
		}
#endif
		u->rxbuf[u->rxwp++] = data;
		if (u->rxwp >= u->rxsize)
			u->rxwp = 0;
	}

	if ((usart->CR1 & USART_CR1_TCIE) && (sr & USART_ISR_TC))
	{
		if (u->txn > 0)
		{
			if (u->rs485_port >= 0)
			{
				usart->CR1 &= ~USART_CR1_RE;
				pin_high(u->rs485_port, u->rs485_pin);
			}
			usart->TDR = u->txbuf[u->txrp++] & u->datamask;
			if (u->txrp >= u->txsize)
				u->txrp = 0;
			u->txn--;
		}
		else
		{
			usart->CR1 &= ~USART_CR1_TCIE;
			usart->ICR = USART_ICR_TCCF;
			if (u->rs485_port >= 0)
			{
				usart->CR1 |= USART_CR1_RE;
				pin_low(u->rs485_port, u->rs485_pin);
			}
		}
	}
}

#if NUM_UARTS >= 1
void USART1_IRQHandler(void) { uart_irq(0); }
#endif
#if NUM_UARTS >= 2
void USART2_IRQHandler(void) { uart_irq(1); }
#endif
#if NUM_UARTS >= 3
void USART3_IRQHandler(void) { uart_irq(2); }
#endif
#if NUM_UARTS >= 4
void UART4_IRQHandler(void) { uart_irq(3); }
#endif
#if NUM_UARTS >= 5
void UART5_IRQHandler(void) { uart_irq(4); }
#endif
#if NUM_UARTS >= 6
void USART6_IRQHandler(void) { uart_irq(5); }
#endif
#if NUM_UARTS >= 7
void UART7_IRQHandler(void) { uart_irq(6); }
#endif
#if NUM_UARTS >= 8
void UART8_IRQHandler(void) { uart_irq(7); }
#endif
#if defined(STM32H7B0xx) && (NUM_UARTS >= 9)
void UART9_IRQHandler(void) { uart_irq(8); }
#endif
#if defined(STM32H7B0xx) && (NUM_UARTS >= 10)
void USART10_IRQHandler(void) { uart_irq(9); }
#endif

void uart_disable_irq(int port)
{
	if (port >= 1 && port <= MAX_SUPPORTED_UARTS)
	{
		NVIC_DisableIRQ(uart_hw[port - 1].irqn);
		__DSB();
		__ISB();
	}
}

void uart_enable_irq(int port)
{
	if (port >= 1 && port <= MAX_SUPPORTED_UARTS)
		NVIC_EnableIRQ(uart_hw[port - 1].irqn);
}

void uart_open(int port, unsigned long speed, int datasize, int parity, int stopbits, int rs485_port, int rs485_pin)
{
	if (port < 1 || port > MAX_SUPPORTED_UARTS)
		return;

	const uart_hw_desc_t *hw = &uart_hw[port - 1];
	volatile uart_struct_t *u = &uarts[port - 1];
	USART_TypeDef *usart = hw->usart;
	uint32_t cr1 = 0;

	uart_disable_irq(port);

	*hw->rcc_reg |= hw->rcc_mask;
	(void)*hw->rcc_reg;

	usart->CR1 = 0;

	u->datamask = (datasize == 7) ? 0x7F : 0xFF;

	if (rs485_port >= 0)
	{
		pin_conf_output(rs485_port, rs485_pin);
		pin_low(rs485_port, rs485_pin);
	}

	u->rxbuf = hw->rxbuf;
	u->rxsize = hw->rxsize;
	u->txbuf = hw->txbuf;
	u->txsize = hw->txsize;
	u->usart = usart;

	u->rxtimeout = 100;
	u->rxinterval = 100;
	u->txtimeout = 1000;
	u->rxn = 0;
	u->rxrp = 0;
	u->rxwp = 0;
	u->txn = 0;
	u->txrp = 0;
	u->txwp = 0;
	u->rs485_port = rs485_port;
	u->rs485_pin = rs485_pin;
	u->goboot = 0;

	unsigned long clk = (unsigned long)(*hw->bus_clk);
	usart->BRR = (clk + (speed / 2UL)) / speed;

	usart->CR2 = ((uint32_t)stopbits << USART_CR2_STOP_Pos);
	usart->CR3 = 0;

	if (datasize == 7 && parity == NOPARITY)
		cr1 |= USART_CR1_M1;
	else if (datasize == 8 && parity != NOPARITY)
		cr1 |= USART_CR1_M0;

	if (parity == ODDPARITY)
		cr1 |= USART_CR1_PCE | USART_CR1_PS;
	else if (parity == EVENPARITY)
		cr1 |= USART_CR1_PCE;

	cr1 |= USART_CR1_RXNEIE_RXFNEIE | USART_CR1_TE | USART_CR1_RE | USART_CR1_FIFOEN;
	usart->CR1 = cr1;

	usart->ICR = 0xFFFFFFFFUL;

	usart->CR1 |= USART_CR1_UE;

	uarts_open |= (1UL << port);

	uart_enable_irq(port);
}

void uart_close(int port)
{
	if (port < 1 || port > MAX_SUPPORTED_UARTS)
		return;
	uarts_open &= ~(1UL << port);
	uart_disable_irq(port);
	uart_hw[port - 1].usart->CR1 = 0;
}

void uart_set_timeouts(int port, int rxtimeout, int rxinterval, int txtimeout)
{
	if (port < 1 || port > MAX_SUPPORTED_UARTS)
		return;
	uarts[port - 1].rxtimeout = rxtimeout;
	uarts[port - 1].rxinterval = rxinterval;
	uarts[port - 1].txtimeout = txtimeout;
}

void uart_send_byte(int port, unsigned char ch)
{
	if (port < 1 || port > MAX_SUPPORTED_UARTS)
		return;
	if (!(uarts_open & (1UL << port)))
		return;
	volatile uart_struct_t* u = &uarts[port - 1];
	while (u->txn >= u->txsize);
	uint32_t pm = uart_enter_critical();
	if (u->rs485_port >= 0)
	{
		u->usart->CR1 &= ~USART_CR1_RE;
		pin_high(u->rs485_port, u->rs485_pin);
	}
	if (u->txn == 0 && (u->usart->ISR & USART_ISR_TXE_TXFNF))
	{
		u->usart->ICR = USART_ICR_TCCF;
		u->usart->TDR = ch & u->datamask;
		u->usart->CR1 |= USART_CR1_TCIE;
	}
	else
	{
		u->txbuf[u->txwp++] = ch;
		if (u->txwp >= u->txsize)
			u->txwp = 0;
		u->txn++;
		u->usart->CR1 |= USART_CR1_TCIE;
	}
	uart_exit_critical(pm);
}

void uart_send(int port, const void* data, int size)
{
	const unsigned char* p = (const unsigned char*)data;
	while (size-- > 0)
		uart_send_byte(port, *p++);
}

void uart_send_str(int port, const char* s)
{
	while (*s)
		uart_send_byte(port, (unsigned char)*s++);
}

void uart_send_ln(int port, const char* s)
{
	uart_send_str(port, s);
	uart_send_byte(port, '\r');
	uart_send_byte(port, '\n');
}

void uart_send_int(int port, int value)
{
	int i;
	unsigned int v;
	char s[12];
	if (value < 0)
	{
		uart_send_byte(port, '-');
		v = (unsigned int)(-(value + 1)) + 1U;
	}
	else
	{
		v = (unsigned int)value;
	}
	for (i = 0; i < 11; i++, v /= 10)
		s[i] = hex[v % 10];
	for (i = 0; i < 10 && s[10 - i] == '0'; i++);
	for (; i < 11; i++)
		uart_send_byte(port, (unsigned char)s[10 - i]);
}

int uart_rx_count(int port)
{
	if (port < 1 || port > MAX_SUPPORTED_UARTS)
		return 0;
	return uarts[port - 1].rxn;
}

int uart_blocking_recv_byte(int port)
{
	int res;
	if (port < 1 || port > MAX_SUPPORTED_UARTS)
		return -1;
	if (!(uarts_open & (1UL << port)))
		return -1;
	volatile uart_struct_t* u = &uarts[port - 1];
	while (1)
	{
		if (u->rxn != 0)
			break;
		msleep(0);
	}
	uint32_t pm = uart_enter_critical();
	res = u->rxbuf[u->rxrp++];
	if (u->rxrp >= u->rxsize)
		u->rxrp = 0;
	u->rxn--;
	uart_exit_critical(pm);
	return res;
}

int uart_recv_byte_timeout(int port, int timeout)
{
	int res, t;
	if (port < 1 || port > MAX_SUPPORTED_UARTS)
		return -1;
	if (!(uarts_open & (1UL << port)))
		return -1;
	volatile uart_struct_t* u = &uarts[port - 1];
	if (timeout == -1)
		timeout = u->rxtimeout;
	else if (timeout == -2)
		timeout = u->rxinterval;
	if (u->rs485_port >= 0)
	{
		while (u->txn != 0 || !(u->usart->ISR & USART_ISR_TC))
		{
			msleep(0);
		}
	}
	for (t = 0; ; t++)
	{
		if (u->rxn > 0)
			break;
		if (t >= timeout)
			return -1;
		msleep(1);
	}
	uint32_t pm = uart_enter_critical();
	res = u->rxbuf[u->rxrp++];
	if (u->rxrp >= u->rxsize)
		u->rxrp = 0;
	u->rxn--;
	uart_exit_critical(pm);
	return res;
}

int uart_recv_byte(int port)
{
	return uart_recv_byte_timeout(port, -1);
}

int uart_recv(int port, void* buffer, int count)
{
	unsigned char* p = (unsigned char*)buffer;
	int ch, n = 0;
	if (count <= 0)
		return 0;
	ch = uart_recv_byte(port);
	if (ch < 0)
		return 0;
	*p++ = (unsigned char)ch;
	count--;
	n++;
	while (count-- > 0)
	{
		ch = uart_recv_byte_timeout(port, -2);
		if (ch < 0)
			return n;
		*p++ = (unsigned char)ch;
		n++;
	}
	return n;
}
