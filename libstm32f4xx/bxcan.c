#include "can.h"
#include "board.h"

#ifndef STM32F401xx

#ifndef CAN_RX_BUF_SIZE
#define CAN_RX_BUF_SIZE     32
#endif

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

static inline CAN_TypeDef *get_can_regs(int port)
{
	if (port == 1) return CAN1;
#ifdef CAN2
	if (port == 2) return CAN2;
#endif
	return 0;
}

static void can_rx_irq_handler(int port, CAN_TypeDef *can)
{
	while (can->RF0R & CAN_RF0R_FMP0)
	{
		can_msg_t msg;
		uint32_t rir = can->sFIFOMailBox[0].RIR;
		uint32_t rdtr = can->sFIFOMailBox[0].RDTR;
		uint32_t rdlr = can->sFIFOMailBox[0].RDLR;
		uint32_t rdhr = can->sFIFOMailBox[0].RDHR;

		if (rir & CAN_RI0R_IDE)
			msg.id = ((rir >> CAN_RI0R_EXID_Pos) & 0x1FFFFFFFUL) | CAN_ID_EXT;
		else
			msg.id = (rir >> CAN_RI0R_STID_Pos) & 0x7FFUL;

		if (rir & CAN_RI0R_RTR)
			msg.id |= CAN_ID_RTR;

		msg.dlc = (uint8_t)(rdtr & CAN_RDT0R_DLC);
		if (msg.dlc > 8) msg.dlc = 8;

		msg.data[0] = (uint8_t)(rdlr >> 0);
		msg.data[1] = (uint8_t)(rdlr >> 8);
		msg.data[2] = (uint8_t)(rdlr >> 16);
		msg.data[3] = (uint8_t)(rdlr >> 24);
		msg.data[4] = (uint8_t)(rdhr >> 0);
		msg.data[5] = (uint8_t)(rdhr >> 8);
		msg.data[6] = (uint8_t)(rdhr >> 16);
		msg.data[7] = (uint8_t)(rdhr >> 24);

		can->RF0R = CAN_RF0R_RFOM0;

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

#if defined(STM32F103x6) || defined(STM32F103xB) || defined(STM32F103xE) || defined(STM32F103xG)
void USB_LP_CAN1_RX0_IRQHandler(void) { can_rx_irq_handler(1, CAN1); }
#else
void CAN1_RX0_IRQHandler(void) { can_rx_irq_handler(1, CAN1); }
#endif

#ifdef CAN2
void CAN2_RX0_IRQHandler(void) { can_rx_irq_handler(2, CAN2); }
#endif

void can_open(int port, uint32_t bitrate)
{
	CAN_TypeDef *can = get_can_regs(port);
	if (!can || bitrate == 0)
		return;

	RCC->APB1ENR |= RCC_APB1ENR_CAN1EN;
#ifdef RCC_APB1ENR_CAN2EN
	if (port == 2)
		RCC->APB1ENR |= RCC_APB1ENR_CAN2EN;
#endif
	(void)RCC->APB1ENR;

	can_rx[port].rp = 0;
	can_rx[port].wp = 0;
	can_rx[port].count = 0;

	can->MCR &= ~CAN_MCR_SLEEP;
	can->MCR |= CAN_MCR_INRQ;
	while (!(can->MSR & CAN_MSR_INAK));

	can->MCR |= CAN_MCR_ABOM;

	uint32_t brp = (uint32_t)apb1clk / (bitrate * 12UL);
	if (brp == 0) brp = 1;
	if (brp > 1024) brp = 1024;

	can->BTR = ((brp - 1UL) << CAN_BTR_BRP_Pos)
	         | ((8UL - 1UL) << CAN_BTR_TS1_Pos)
	         | ((3UL - 1UL) << CAN_BTR_TS2_Pos)
	         | ((1UL - 1UL) << CAN_BTR_SJW_Pos);

	CAN1->FMR |= CAN_FMR_FINIT;
#ifdef CAN2
	CAN1->FMR = (CAN1->FMR & ~(0x3FUL << 8)) | (14UL << 8) | CAN_FMR_FINIT;
#endif

	uint32_t filter_idx = (port == 2) ? 14UL : 0UL;
	uint32_t filter_bit = (1UL << filter_idx);

	CAN1->FA1R &= ~filter_bit;
	CAN1->FS1R |= filter_bit;
	CAN1->FM1R &= ~filter_bit;
	CAN1->FFA1R &= ~filter_bit;
	CAN1->sFilterRegister[filter_idx].FR1 = 0;
	CAN1->sFilterRegister[filter_idx].FR2 = 0;
	CAN1->FA1R |= filter_bit;
	CAN1->FMR &= ~CAN_FMR_FINIT;

	can->MCR &= ~CAN_MCR_INRQ;
	while (can->MSR & CAN_MSR_INAK);

	can->IER |= CAN_IER_FMPIE0;

#if defined(STM32F103x6) || defined(STM32F103xB) || defined(STM32F103xE) || defined(STM32F103xG)
	NVIC_EnableIRQ(USB_LP_CAN1_RX0_IRQn);
#else
	if (port == 1) NVIC_EnableIRQ(CAN1_RX0_IRQn);
#ifdef CAN2
	if (port == 2) NVIC_EnableIRQ(CAN2_RX0_IRQn);
#endif
#endif
}

void can_close(int port)
{
	CAN_TypeDef *can = get_can_regs(port);
	if (!can) return;
	can->IER = 0;
	can->MCR |= CAN_MCR_SLEEP;
}

int can_send(int port, const can_msg_t *msg)
{
	CAN_TypeDef *can = get_can_regs(port);
	if (!can || !msg) return -1;

	uint32_t tsr = can->TSR;
	int mbox = -1;
	if (tsr & CAN_TSR_TME0) mbox = 0;
	else if (tsr & CAN_TSR_TME1) mbox = 1;
	else if (tsr & CAN_TSR_TME2) mbox = 2;

	if (mbox < 0)
		return -1;

	uint32_t tir = 0;
	if (msg->id & CAN_ID_EXT)
		tir = ((msg->id & 0x1FFFFFFFUL) << CAN_TI0R_EXID_Pos) | CAN_TI0R_IDE;
	else
		tir = ((msg->id & 0x7FFUL) << CAN_TI0R_STID_Pos);

	if (msg->id & CAN_ID_RTR)
		tir |= CAN_TI0R_RTR;

	uint8_t dlc = (msg->dlc > 8) ? 8 : msg->dlc;
	can->sTxMailBox[mbox].TDTR = dlc;
	can->sTxMailBox[mbox].TDLR = ((uint32_t)msg->data[0] << 0)
	                           | ((uint32_t)msg->data[1] << 8)
	                           | ((uint32_t)msg->data[2] << 16)
	                           | ((uint32_t)msg->data[3] << 24);
	can->sTxMailBox[mbox].TDHR = ((uint32_t)msg->data[4] << 0)
	                           | ((uint32_t)msg->data[5] << 8)
	                           | ((uint32_t)msg->data[6] << 16)
	                           | ((uint32_t)msg->data[7] << 24);

	can->sTxMailBox[mbox].TIR = tir | CAN_TI0R_TXRQ;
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

#endif
