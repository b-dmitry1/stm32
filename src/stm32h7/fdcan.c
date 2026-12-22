#include "board.h"

#ifndef CAN_RX_BUF_SIZE
#define CAN_RX_BUF_SIZE     32
#endif

#define FDCAN_MSG_RAM_BASE          0x4000AC00UL
#define FDCAN1_RX_FIFO0_OFFSET      0U
#define FDCAN1_TX_FIFO_OFFSET       64U
#define FDCAN2_RX_FIFO0_OFFSET      128U
#define FDCAN2_TX_FIFO_OFFSET       192U

typedef struct
{
	can_msg_t buf[CAN_RX_BUF_SIZE];
	volatile uint8_t rp;
	volatile uint8_t wp;
	volatile uint8_t count;
} can_ring_t;

static can_ring_t can_rx[3];

__attribute__((weak)) void can_rx_callback(int port, const can_msg_t *msg)
{
	(void)port;
	(void)msg;
}

static inline FDCAN_GlobalTypeDef *get_fdcan_regs(int port)
{
	if (port == 1) return FDCAN1;
	if (port == 2) return FDCAN2;
	return 0;
}

static void fdcan_rx_irq_handler(int port, FDCAN_GlobalTypeDef *fdcan)
{
	if (fdcan->IR & FDCAN_IR_RF0N)
	{
		fdcan->IR = FDCAN_IR_RF0N;

		uint32_t base_offset = (port == 2) ? FDCAN2_RX_FIFO0_OFFSET : FDCAN1_RX_FIFO0_OFFSET;
		volatile uint32_t *fifo_ram = (volatile uint32_t *)(FDCAN_MSG_RAM_BASE + base_offset * 4UL);

		while ((fdcan->RXF0S & FDCAN_RXF0S_F0FL) > 0)
		{
			uint32_t get_idx = (fdcan->RXF0S & FDCAN_RXF0S_F0GI) >> FDCAN_RXF0S_F0GI_Pos;
			volatile uint32_t *elem = &fifo_ram[get_idx * 4U];

			uint32_t w0 = elem[0];
			uint32_t w1 = elem[1];
			uint32_t d0 = elem[2];
			uint32_t d1 = elem[3];

			can_msg_t msg;
			if (w0 & (1UL << 30))
				msg.id = (w0 & 0x1FFFFFFFUL) | CAN_ID_EXT;
			else
				msg.id = (w0 >> 18) & 0x7FFUL;

			if (w0 & (1UL << 29))
				msg.id |= CAN_ID_RTR;

			msg.dlc = (uint8_t)((w1 >> 16) & 0x0FU);
			if (msg.dlc > 8) msg.dlc = 8;

			msg.data[0] = (uint8_t)(d0 >> 0);
			msg.data[1] = (uint8_t)(d0 >> 8);
			msg.data[2] = (uint8_t)(d0 >> 16);
			msg.data[3] = (uint8_t)(d0 >> 24);
			msg.data[4] = (uint8_t)(d1 >> 0);
			msg.data[5] = (uint8_t)(d1 >> 8);
			msg.data[6] = (uint8_t)(d1 >> 16);
			msg.data[7] = (uint8_t)(d1 >> 24);

			fdcan->RXF0A = get_idx;

			can_ring_t *r = &can_rx[port];
			if (r->count < CAN_RX_BUF_SIZE)
			{
				r->buf[r->wp] = msg;
				r->wp = (uint8_t)((r->wp + 1U) % CAN_RX_BUF_SIZE);
				r->count++;
			}

			can_rx_callback(port, &msg);
		}
	}
}

void FDCAN1_IT0_IRQHandler(void) { fdcan_rx_irq_handler(1, FDCAN1); }
void FDCAN2_IT0_IRQHandler(void) { fdcan_rx_irq_handler(2, FDCAN2); }

void can_open(int port, uint32_t bitrate)
{
	FDCAN_GlobalTypeDef *fdcan = get_fdcan_regs(port);
	if (!fdcan || bitrate == 0)
		return;

#ifdef STM32H7B0xx
	RCC->CDCCIP1R &= ~RCC_CDCCIP1R_FDCANSEL;
#else
	RCC->D2CCIP1R &= ~RCC_D2CCIP1R_FDCANSEL;
#endif

	RCC->APB1HENR |= RCC_APB1HENR_FDCANEN;
	(void)RCC->APB1HENR;

	can_rx[port].rp = 0;
	can_rx[port].wp = 0;
	can_rx[port].count = 0;

	fdcan->CCCR &= ~FDCAN_CCCR_CSR;
	while (fdcan->CCCR & FDCAN_CCCR_CSA);

	fdcan->CCCR |= FDCAN_CCCR_INIT;
	while (!(fdcan->CCCR & FDCAN_CCCR_INIT));

	fdcan->CCCR |= FDCAN_CCCR_CCE;
	fdcan->CCCR &= ~(FDCAN_CCCR_FDOE | FDCAN_CCCR_BRSE);

	uint32_t clk = (canclk > 0) ? (uint32_t)canclk
	             : ((xtal_hz > 0) ? (uint32_t)xtal_hz : 25000000UL);
	uint32_t best_brp = 1, best_ntseg1 = 4, best_ntseg2 = 1, best_err = 0xFFFFFFFFUL;

	/* Pick a bit timing with the smallest bitrate error */
	for (uint32_t tq = 8; tq <= 25; tq++)
	{
		uint32_t div = bitrate * tq;
		uint32_t brp = (clk + div / 2UL) / div;
		if (brp < 1UL)
			brp = 1UL;
		if (brp > 512UL)
			continue;

		uint32_t actual = clk / (brp * tq);
		uint32_t err = (actual > bitrate) ? (actual - bitrate) : (bitrate - actual);

		if (err < best_err)
		{
			uint32_t tseg2 = tq / 4UL;
			uint32_t tseg1;
			if (tseg2 < 1UL)
				tseg2 = 1UL;
			tseg1 = tq - 1UL - tseg2;

			best_err = err;
			best_brp = brp;
			best_ntseg1 = tseg1 - 1UL;
			best_ntseg2 = tseg2 - 1UL;
		}
	}

	fdcan->NBTP = (0UL << FDCAN_NBTP_NSJW_Pos)
	            | ((best_brp - 1UL) << FDCAN_NBTP_NBRP_Pos)
	            | (best_ntseg1 << FDCAN_NBTP_NTSEG1_Pos)
	            | (best_ntseg2 << FDCAN_NBTP_NTSEG2_Pos);

	fdcan->GFC = 0;

	uint32_t rx_off = (port == 2) ? FDCAN2_RX_FIFO0_OFFSET : FDCAN1_RX_FIFO0_OFFSET;
	uint32_t tx_off = (port == 2) ? FDCAN2_TX_FIFO_OFFSET  : FDCAN1_TX_FIFO_OFFSET;

	fdcan->SIDFC = 0;
	fdcan->XIDFC = 0;
	fdcan->RXF0C = (16UL << FDCAN_RXF0C_F0S_Pos) | (rx_off << FDCAN_RXF0C_F0SA_Pos);
	fdcan->RXESC = 0;
	fdcan->TXBC  = (8UL << FDCAN_TXBC_TFQS_Pos) | (tx_off << FDCAN_TXBC_TBSA_Pos);
	fdcan->TXESC = 0;

	fdcan->IR = 0xFFFFFFFFUL;
	fdcan->IE = FDCAN_IE_RF0NE;
	fdcan->ILS = 0;
	fdcan->ILE = FDCAN_ILE_EINT0;

	fdcan->CCCR &= ~FDCAN_CCCR_INIT;
	while (fdcan->CCCR & FDCAN_CCCR_INIT);

	NVIC_EnableIRQ((port == 2) ? FDCAN2_IT0_IRQn : FDCAN1_IT0_IRQn);
}

void can_close(int port)
{
	FDCAN_GlobalTypeDef *fdcan = get_fdcan_regs(port);
	if (!fdcan) return;
	fdcan->ILE = 0;
	fdcan->CCCR |= FDCAN_CCCR_INIT;
}

int can_send(int port, const can_msg_t *msg)
{
	FDCAN_GlobalTypeDef *fdcan = get_fdcan_regs(port);
	if (!fdcan || !msg) return -1;

	if (fdcan->TXFQS & FDCAN_TXFQS_TFQF)
		return -1;

	uint32_t put_idx = (fdcan->TXFQS & FDCAN_TXFQS_TFQPI) >> FDCAN_TXFQS_TFQPI_Pos;
	uint32_t base_offset = (port == 2) ? FDCAN2_TX_FIFO_OFFSET : FDCAN1_TX_FIFO_OFFSET;
	volatile uint32_t *elem = (volatile uint32_t *)(FDCAN_MSG_RAM_BASE + (base_offset + put_idx * 4U) * 4UL);

	uint32_t w0 = 0;
	if (msg->id & CAN_ID_EXT)
		w0 = (msg->id & 0x1FFFFFFFUL) | (1UL << 30);
	else
		w0 = (msg->id & 0x7FFUL) << 18;

	if (msg->id & CAN_ID_RTR)
		w0 |= (1UL << 29);

	uint8_t dlc = (msg->dlc > 8) ? 8 : msg->dlc;
	uint32_t w1 = ((uint32_t)dlc << 16);

	elem[0] = w0;
	elem[1] = w1;
	elem[2] = ((uint32_t)msg->data[0] << 0)
	        | ((uint32_t)msg->data[1] << 8)
	        | ((uint32_t)msg->data[2] << 16)
	        | ((uint32_t)msg->data[3] << 24);
	elem[3] = ((uint32_t)msg->data[4] << 0)
	        | ((uint32_t)msg->data[5] << 8)
	        | ((uint32_t)msg->data[6] << 16)
	        | ((uint32_t)msg->data[7] << 24);

	fdcan->TXBAR = (1UL << put_idx);
	return 0;
}

int can_rx_count(int port)
{
	if (port < 1 || port > 2) return 0;
	return can_rx[port].count;
}

int can_recv(int port, can_msg_t *msg)
{
	if (port < 1 || port > 2 || !msg) return 0;
	can_ring_t *r = &can_rx[port];
	if (r->count == 0)
		return 0;

	uint32_t pm = __get_PRIMASK();
	__disable_irq();
	*msg = r->buf[r->rp];
	r->rp = (uint8_t)((r->rp + 1U) % CAN_RX_BUF_SIZE);
	r->count--;
	if (!pm) __enable_irq();

	return 1;
}
