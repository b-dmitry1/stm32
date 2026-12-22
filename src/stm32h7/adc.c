#include "board.h"

static void adc_delay_us(volatile uint32_t loops)
{
	while (loops--)
		__NOP();
}

static inline ADC_TypeDef *get_adc_regs(int adc_num)
{
	if (adc_num == 1) return ADC1;
#ifdef ADC2
	if (adc_num == 2) return ADC2;
#endif
	return 0;
}

void adc_open(int adc_num)
{
	ADC_TypeDef *adc = get_adc_regs(adc_num);
	if (!adc)
		return;

#if defined(STM32F1)
	if (adc_num == 1)
		RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
#ifdef RCC_APB2ENR_ADC2EN
	else if (adc_num == 2)
		RCC->APB2ENR |= RCC_APB2ENR_ADC2EN;
#endif
	(void)RCC->APB2ENR;

	adc->CR1 = 0;
	adc->CR2 = ADC_CR2_ADON;
	adc_delay_us(100);

	adc->CR2 |= ADC_CR2_RSTCAL;
	while (adc->CR2 & ADC_CR2_RSTCAL);

	adc->CR2 |= ADC_CR2_CAL;
	while (adc->CR2 & ADC_CR2_CAL);

	adc->CR2 |= ADC_CR2_EXTTRIG | (7UL << ADC_CR2_EXTSEL_Pos);

#elif defined(STM32F4)
	if (adc_num == 1)
		RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
#ifdef RCC_APB2ENR_ADC2EN
	else if (adc_num == 2)
		RCC->APB2ENR |= RCC_APB2ENR_ADC2EN;
#endif
	(void)RCC->APB2ENR;

	ADC->CCR = (ADC->CCR & ~ADC_CCR_ADCPRE) | ADC_CCR_ADCPRE_0;

	adc->CR1 = 0;
	adc->CR2 = ADC_CR2_ADON;
	adc_delay_us(100);

#elif defined(STM32H7)
#ifdef STM32H7B0xx
	RCC->SRDCCIPR = (RCC->SRDCCIPR & ~RCC_SRDCCIPR_ADCSEL) | (2UL << RCC_SRDCCIPR_ADCSEL_Pos);
	RCC->AHB1ENR |= RCC_AHB1ENR_ADC12EN;
	(void)RCC->AHB1ENR;
#else
	RCC->D3CCIPR = (RCC->D3CCIPR & ~RCC_D3CCIPR_ADCSEL) | (2UL << RCC_D3CCIPR_ADCSEL_Pos);
	RCC->AHB1ENR |= RCC_AHB1ENR_ADC12EN;
	(void)RCC->AHB1ENR;
#endif

	{
		uint32_t adc_src = (perclk > 0) ? (uint32_t)perclk : 64000000UL;
		uint32_t presc = 0;
		uint32_t div = 1;

		while ((adc_src / div) > 25000000UL && presc < 15)
		{
			div <<= 1;
			presc++;
		}
		ADC12_COMMON->CCR = (ADC12_COMMON->CCR & ~ADC_CCR_PRESC)
		                  | (presc << ADC_CCR_PRESC_Pos);
	}

	if (adc->CR & ADC_CR_ADEN)
	{
		adc->CR |= ADC_CR_ADDIS;
		while (adc->CR & ADC_CR_ADEN);
	}

	adc->CR &= ~ADC_CR_DEEPPWD;
	adc->CR |= ADC_CR_ADVREGEN;
	adc_delay_us(2000);

	adc->CR &= ~ADC_CR_ADCALDIF;
	adc->CR |= ADC_CR_ADCAL;
	while (adc->CR & ADC_CR_ADCAL);

	/* 12-bit resolution: 010 in CFGR.RES */
	adc->CFGR = (2UL << ADC_CFGR_RES_Pos);

	adc->ISR = ADC_ISR_ADRDY;
	adc->CR |= ADC_CR_ADEN;
	while (!(adc->ISR & ADC_ISR_ADRDY));
#endif
}

void adc_close(int adc_num)
{
	ADC_TypeDef *adc = get_adc_regs(adc_num);
	if (!adc)
		return;

#if defined(STM32H7)
	if (adc->CR & ADC_CR_ADEN)
	{
		adc->CR |= ADC_CR_ADDIS;
		while (adc->CR & ADC_CR_ADEN);
	}
	adc->CR &= ~ADC_CR_ADVREGEN;
	adc->CR |= ADC_CR_DEEPPWD;
#else
	adc->CR2 = 0;
#endif
}

void adc_start(int adc_num, int channel)
{
	ADC_TypeDef *adc = get_adc_regs(adc_num);
	if (!adc || channel < 0 || channel > 18)
		return;

	uint32_t ch = (uint32_t)channel;

#if defined(STM32F1) || defined(STM32F4)
	if (ch < 10U)
	{
		uint32_t shift = ch * 3U;
		adc->SMPR2 = (adc->SMPR2 & ~(7UL << shift)) | (4UL << shift);
	}
	else
	{
		uint32_t shift = (ch - 10U) * 3U;
		adc->SMPR1 = (adc->SMPR1 & ~(7UL << shift)) | (4UL << shift);
	}

	adc->SQR1 = 0;
	adc->SQR3 = ch;
	adc->SR = 0;

	adc->CR2 |= ADC_CR2_SWSTART;

#elif defined(STM32H7)
	adc->PCSEL |= (1UL << ch);

	if (ch < 10U)
	{
		uint32_t shift = ch * 3U;
		adc->SMPR1 = (adc->SMPR1 & ~(7UL << shift)) | (5UL << shift);
	}
	else
	{
		uint32_t shift = (ch - 10U) * 3U;
		adc->SMPR2 = (adc->SMPR2 & ~(7UL << shift)) | (5UL << shift);
	}

	adc->SQR1 = (ch << ADC_SQR1_SQ1_Pos);
	adc->ISR = ADC_ISR_EOC | ADC_ISR_EOS | ADC_ISR_OVR;

	adc->CR |= ADC_CR_ADSTART;
#endif
}

int adc_poll(int adc_num, int *result)
{
	ADC_TypeDef *adc = get_adc_regs(adc_num);
	if (!adc)
		return -1;

#if defined(STM32F1) || defined(STM32F4)
	if (!(adc->SR & ADC_SR_EOC))
		return 0;

	if (result)
		*result = (int)(adc->DR & 0x0FFFUL);
	return 1;

#elif defined(STM32H7)
	if (!(adc->ISR & ADC_ISR_EOC))
		return 0;

	if (result)
		*result = (int)(adc->DR & 0x0FFFUL);
	return 1;
#endif
}

int adc_read(int adc_num, int channel)
{
	if (!get_adc_regs(adc_num) || channel < 0 || channel > 18)
		return -1;

	adc_start(adc_num, channel);

	int val = 0;
	uint32_t timeout = 100000UL;
	while (timeout--)
	{
		if (adc_poll(adc_num, &val) == 1)
			return val;
	}
	return -1;
}

int adc_read_mv(int adc_num, int channel, int vref_mv)
{
	int raw = adc_read(adc_num, channel);
	if (raw < 0)
		return -1;
	return (raw * vref_mv + 2047) / 4095;
}
