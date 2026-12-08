#ifndef BOARD_H
#define BOARD_H

#include "config.h"

#ifdef STM32F1
#include "stm32f10x.h"
#endif

#ifdef STM32F4
#include "stm32f4xx.h"
#endif

#ifdef STM32H7
#include "stm32h7xx.h"
#endif

#include "adc.h"
#include "can.h"
#include "dac.h"
#include "flash.h"
#include "gpio.h"
#include "i2c.h"
#include "ltdc.h"
#include "mpu.h"
#include "rcc.h"
#include "sdram.h"
#include "spi.h"
#include "timer.h"
#include "uart.h"

#define WEAK __attribute__ ((weak))
#define PACKED	__attribute__((__packed__))

extern volatile int ticks;
	
#ifdef __cplusplus
extern "C" {
#endif

void board_init(void);
void clock_changed(void);
void WEAK msleep(int ms);
int get_tick_count(void);

#ifdef __cplusplus
}
#endif

#endif
