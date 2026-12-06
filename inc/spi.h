#ifndef SPI_H
#define SPI_H

#include <stdint.h>
#include "board.h"

#define SPI_DMA_THRESHOLD    16U

#define SPI_NOCS             -1, -1

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*spi_callback_t)(void);

void spi_open(int port, uint32_t speed_hz, int msb_first);
void spi_close(int port);

void spi_transfer(int port,
                  int cs_port, int cs_pin,
                  const void *tx_buf, uint32_t tx_len,
                  void *rx_buf, uint32_t rx_len,
                  spi_callback_t cb);

int spi_is_busy(int port);

#ifdef __cplusplus
}
#endif

#endif
