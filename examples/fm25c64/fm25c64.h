#pragma once

#include "gpio.h"

void fm25_read(int spi, pin_t cs_pin, unsigned short addr, void *buffer, unsigned short count);
void fm25_write(int spi, pin_t cs_pin, unsigned short addr, const void *buffer, unsigned short count);
