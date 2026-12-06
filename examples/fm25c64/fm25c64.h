#pragma once

void fm25_read(int spi, int cs_port, int cs_pin, unsigned short addr, void *buffer, unsigned short count);
void fm25_write(int spi, int cs_port, int cs_pin, unsigned short addr, const void *buffer, unsigned short count);
