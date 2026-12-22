#ifndef SDRAM_H
#define SDRAM_H

#include "board.h"

#define SDRAM_BANK1_ADDR    0xC0000000UL
#define SDRAM_BANK2_ADDR    0xD0000000UL

/*
  bank: 1 or 2
  cas_latency: 2 or 3
  read_burst: 0 - disable, 1 - enable
  data_width: 8 or 16 or 32
  num_banks: 2 or 4
  rows: 11 to 13
  cols: 8 to 11
*/
#ifdef __cplusplus
extern "C" {
#endif

void sdram_init_bank(int bank, int cas_latency, int burst_read, int data_width, int num_banks, int rows, int cols);

#ifdef __cplusplus
}
#endif

#endif
