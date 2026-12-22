#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>
#include "board.h"

#define TIMER_PERIOD_NS(nanoseconds)	((unsigned long long)(nanoseconds  * 1ull))
#define TIMER_PERIOD_US(microseconds)	((unsigned long long)(microseconds * 1000ull))
#define TIMER_PERIOD_MS(milliseconds)	((unsigned long long)(milliseconds * 1000000ull))
#define TIMER_PERIOD_S(seconds)		((unsigned long long)(seconds      * 1000000000ull))

#ifdef __cplusplus
extern "C" {
#endif

void timer_enable_irq(int number);
void timer_disable_irq(int number);
void timer_power_on(int number);
void timer_power_off(int number);

void timer_init_periodic_ns(int number, unsigned long long period_ns, void (*callback)(void));
uint32_t timer_pwm_init(int number, uint32_t freq_hz);
void timer_pwm_set(int number, int channel, uint32_t value);
void timer_pwm_set_u16(int number, int channel, uint16_t duty);
void timer_disable(int number);

#ifdef __cplusplus
}
#endif

#endif
