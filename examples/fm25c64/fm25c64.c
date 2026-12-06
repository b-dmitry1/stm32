#include "board.h"
#include "fm25c64.h"

void fm25_read(int spi, int cs_port, int cs_pin, unsigned short addr, void *buffer, unsigned short count)
{
	unsigned char tx[] = {0x03, addr >> 8, addr & 0xFF};
	spi_transfer(spi, cs_port, cs_pin, tx, sizeof(tx), buffer, count, 0);
}

void fm25_write(int spi, int cs_port, int cs_pin, unsigned short addr, const void *buffer, unsigned short count)
{
	unsigned char tx1[] = {0x06};
	unsigned char tx2[] = {0x03, addr >> 8, addr & 0xFF};
	unsigned char tx3[] = {0x04};
	spi_transfer(spi, cs_port, cs_pin, tx1, sizeof(tx1), 0, 0, 0);
	pin_low(cs_port, cs_pin);
	spi_transfer(spi, SPI_NOCS, tx2, sizeof(tx2), 0, 0, 0);
	spi_transfer(spi, SPI_NOCS, buffer, count, 0, 0, 0);
	pin_high(cs_port, cs_pin);
	spi_transfer(spi, cs_port, cs_pin, tx3, sizeof(tx3), 0, 0, 0);
}
