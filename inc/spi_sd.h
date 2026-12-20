#ifndef SPI_SD_H
#define SPI_SD_H

#include <stdint.h>
#include "gpio.h"

#define SD_TYPE_NONE    0
#define SD_TYPE_MMC     1
#define SD_TYPE_SD1     2
#define SD_TYPE_SD2     3
#define SD_TYPE_SDHC    4

#define SD_OK           0
#define SD_ERR_INIT    -1
#define SD_ERR_TIMEOUT -2
#define SD_ERR_READ    -3
#define SD_ERR_WRITE   -4

void spi_sd_configure(int spi_port, pin_t cs_pin);

int spi_sd_init(void);

int spi_sd_get_type(void);

int spi_sd_read_sectors(uint8_t *buf, uint32_t sector, uint32_t count);
int spi_sd_write_sectors(const uint8_t *buf, uint32_t sector, uint32_t count);

uint32_t spi_sd_get_sector_count(void);

#endif
