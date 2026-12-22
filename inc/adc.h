#ifndef ADC_H
#define ADC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void adc_open(int adc_num);
void adc_close(int adc_num);

int adc_read(int adc_num, int channel);

int adc_read_mv(int adc_num, int channel, int vref_mv);

void adc_start(int adc_num, int channel);

int adc_poll(int adc_num, int *result);

#ifdef __cplusplus
}
#endif

#endif
