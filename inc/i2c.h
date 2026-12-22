#ifndef I2C_H
#define I2C_H

#include <stdint.h>
#include "board.h"

#define I2C_SPEED_100K      100000UL
#define I2C_SPEED_400K      400000UL

#define I2C_OK              0
#define I2C_ERR_NACK       -1
#define I2C_ERR_BUS        -2
#define I2C_ERR_TIMEOUT    -3

typedef void (*i2c_callback_t)(int status);

#ifdef __cplusplus
extern "C" {
#endif

void i2c_open(int port, uint32_t speed_hz);
void i2c_close(int port);

int i2c_transfer(int port, uint8_t dev_addr,
	const void* tx_buf, uint32_t tx_len,
	void* rx_buf, uint32_t rx_len,
	i2c_callback_t cb);

int i2c_write_two(int port, uint8_t dev_addr,
	const void* hdr_buf, uint32_t hdr_len,
	const void* data_buf, uint32_t data_len,
	i2c_callback_t cb);

int i2c_is_busy(int port);

#ifdef __cplusplus
}
#endif

#endif
