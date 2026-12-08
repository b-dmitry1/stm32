#include "dac.h"
#include "board.h"

#if !defined(STM32F10X_MD) && (defined(DAC) || defined(DAC1))

#ifndef DAC1
#define DAC1 DAC
#endif

static void dac_delay_us(volatile uint32_t loops)
{
	while (loops--)
		__NOP();
}

void dac_open(int channel)
{
	if (channel != 1 && channel != 2)
		return;

#if defined(STM32F1XX) || defined(STM32F4XX)
	RCC->APB1ENR |= RCC_APB1ENR_DACEN;
	(void)RCC->APB1ENR;
#elif defined(STM32H7XX)
	RCC->APB1LENR |= RCC_APB1LENR_DAC12EN;
	(void)RCC->APB1LENR;
#endif

	int pin = (channel == 1) ? 4 : 5;
	pin_conf(PORTA, pin, 0, PIN_MODE_ANALOG, PIN_TYPE_PUSHPULL, PIN_PULL_FLOAT, PIN_SPEED_LOW);

	if (channel == 1)
	{
#if defined(STM32H7XX)
		DAC1->MCR &= ~DAC_MCR_MODE1;
#endif
		DAC1->CR &= ~(DAC_CR_EN1 | DAC_CR_TEN1 | DAC_CR_WAVE1);
#ifdef DAC_CR_BOFF1
		DAC1->CR &= ~DAC_CR_BOFF1;
#endif
		DAC1->DHR12R1 = 2048U;
		DAC1->CR |= DAC_CR_EN1;
	}
	else
	{
#if defined(STM32H7XX)
		DAC1->MCR &= ~DAC_MCR_MODE2;
#endif
		DAC1->CR &= ~(DAC_CR_EN2 | DAC_CR_TEN2 | DAC_CR_WAVE2);
#ifdef DAC_CR_BOFF2
		DAC1->CR &= ~DAC_CR_BOFF2;
#endif
		DAC1->DHR12R2 = 2048U;
		DAC1->CR |= DAC_CR_EN2;
	}

	dac_delay_us(1500);
}

void dac_close(int channel)
{
	if (channel == 1)
		DAC1->CR &= ~DAC_CR_EN1;
	else if (channel == 2)
		DAC1->CR &= ~DAC_CR_EN2;
}

void dac_write(int channel, uint16_t value)
{
	if (channel == 1)
		DAC1->DHR12R1 = value & 0x0FFFU;
	else if (channel == 2)
		DAC1->DHR12R2 = value & 0x0FFFU;
}

void dac_write_u16(int channel, uint16_t sample)
{
	if (channel == 1)
		DAC1->DHR12R1 = sample >> 4;
	else if (channel == 2)
		DAC1->DHR12R2 = sample >> 4;
}

void dac_write_dual(uint16_t ch1_val, uint16_t ch2_val)
{
	DAC1->DHR12RD = ((uint32_t)(ch2_val & 0x0FFFU) << 16) | (ch1_val & 0x0FFFU);
}

#else

void dac_open(int channel) { (void)channel; }
void dac_close(int channel) { (void)channel; }
void dac_write(int channel, uint16_t value) { (void)channel; (void)value; }
void dac_write_u16(int channel, uint16_t sample) { (void)channel; (void)sample; }
void dac_write_dual(uint16_t ch1_val, uint16_t ch2_val) { (void)ch1_val; (void)ch2_val; }

#endif
