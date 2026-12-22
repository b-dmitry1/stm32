#ifndef DAC_H
#define DAC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void dac_open(int channel);
void dac_close(int channel);

void dac_write(int channel, uint16_t value);

void dac_write_u16(int channel, uint16_t sample);

void dac_write_dual(uint16_t ch1_val, uint16_t ch2_val);

#ifdef __cplusplus
}
#endif

#endif
