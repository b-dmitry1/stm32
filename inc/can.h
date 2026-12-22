#ifndef CAN_H
#define CAN_H

#include <stdint.h>

#define CAN_ID_EXT      (1UL << 31)
#define CAN_ID_RTR      (1UL << 30)

typedef struct
{
	uint32_t id;
	uint8_t  dlc;
	uint8_t  data[8];
} can_msg_t;

#ifdef __cplusplus
extern "C" {
#endif

void can_open(int port, uint32_t bitrate);
void can_close(int port);

int can_send(int port, const can_msg_t *msg);

int can_recv(int port, can_msg_t *msg);

int can_rx_count(int port);

void can_rx_callback(int port, const can_msg_t *msg);

#ifdef __cplusplus
}
#endif

#endif
