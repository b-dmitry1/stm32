#include "board.h"

/* STM32F4 CMSIS header uses old-style bit names without _Pos fields */
#ifndef TIM_CCMR1_OC1M_Pos
#define TIM_CCMR1_OC1M_Pos  4U
#define TIM_CCMR1_OC2M_Pos  12U
#define TIM_CCMR2_OC3M_Pos  4U
#define TIM_CCMR2_OC4M_Pos  12U
#endif

static void (*timer_callbacks[10])(void) = { 0 };
static uint32_t timer_arr_cache[10] = { 0 };

static TIM_TypeDef *tim_regs(int number)
{
	switch (number)
	{
		case 2: if (RCC->APB1ENR & RCC_APB1ENR_TIM2EN) return TIM2; break;
		case 3: if (RCC->APB1ENR & RCC_APB1ENR_TIM3EN) return TIM3; break;
		case 4: if (RCC->APB1ENR & RCC_APB1ENR_TIM4EN) return TIM4; break;
	}
	return (TIM_TypeDef *)0;
}

static void timer_irq(int number)
{
	if (timer_callbacks[number] != 0)
		timer_callbacks[number]();
}

void TIM2_IRQHandler(void)
{
	timer_irq(2);
	TIM2->SR = 0;
}

void TIM3_IRQHandler(void)
{
	timer_irq(3);
	TIM3->SR = 0;
}

void TIM4_IRQHandler(void)
{
	timer_irq(4);
	TIM4->SR = 0;
}

void timer_enable_irq(int number)
{
	switch (number)
	{
		case 2: NVIC_EnableIRQ(TIM2_IRQn); break;
		case 3: NVIC_EnableIRQ(TIM3_IRQn); break;
		case 4: NVIC_EnableIRQ(TIM4_IRQn); break;
	}
}

void timer_disable_irq(int number)
{
	switch (number)
	{
		case 2: NVIC_DisableIRQ(TIM2_IRQn); break;
		case 3: NVIC_DisableIRQ(TIM3_IRQn); break;
		case 4: NVIC_DisableIRQ(TIM4_IRQn); break;
	}
}

void timer_power_on(int number)
{
	switch (number)
	{
		case 2: RCC->APB1ENR |= RCC_APB1ENR_TIM2EN; break;
		case 3: RCC->APB1ENR |= RCC_APB1ENR_TIM3EN; break;
		case 4: RCC->APB1ENR |= RCC_APB1ENR_TIM4EN; break;
	}
}

void timer_power_off(int number)
{
	switch (number)
	{
		case 2: RCC->APB1ENR &= ~RCC_APB1ENR_TIM2EN; break;
		case 3: RCC->APB1ENR &= ~RCC_APB1ENR_TIM3EN; break;
		case 4: RCC->APB1ENR &= ~RCC_APB1ENR_TIM4EN; break;
	}
}

static unsigned int timer_get_clk(void)
{
	return (unsigned int)apb1timclk;
}

static void timer_reset_regs(TIM_TypeDef *regs)
{
	regs->CR1 &= ~0x03FF;
	regs->CR2 &= ~0x00F8;
	regs->SMCR = 0x0000;
	regs->DIER &= ~0x5FAF;
	regs->CCMR1 = 0x0000;
	regs->CCMR2 = 0x0000;
	regs->CCER &= ~0x3333;
}

void timer_init_periodic_ns(int number, unsigned long long period_ns, void (*callback)(void))
{
	TIM_TypeDef *regs;
	unsigned long long v;
	uint32_t psc, arr;

	timer_disable_irq(number);

	timer_power_on(number);

	regs = tim_regs(number);
	if (regs == (TIM_TypeDef *)0)
	{
		return;
	}

	/* Stop timer and set default values */
	timer_reset_regs(regs);

	/* Do not start the timer if period_ns == 0 */
	if (period_ns == 0)
	{
		return;
	}

	/* Timer increment is TIMCLK / (PSC + 1) */
	v = period_ns * (unsigned long long)timer_get_clk() / 1000000000ull;
	if (v == 0)
		v = 1;

	psc = (uint32_t)((v + 65534ull) / 65535ull);
	if (psc > 65536UL)
		psc = 65536UL;

	arr = (uint32_t)(v / psc);
	if (arr == 0)
		arr = 1;
	if (arr > 65536UL)
		arr = 65536UL;

	/* Set callback */
	timer_callbacks[number] = callback;
	timer_arr_cache[number] = arr - 1;

	/* Program and enable timer */
	regs->PSC = (uint16_t)(psc - 1);
	regs->ARR = (uint16_t)(arr - 1);
	regs->EGR = TIM_EGR_UG;
	regs->SR = 0;

	if (callback != 0)
	{
		regs->DIER |= TIM_DIER_UIE;
		timer_enable_irq(number);
	}

	regs->CR1 |= TIM_CR1_CEN;
}

uint32_t timer_pwm_init(int number, uint32_t freq_hz)
{
	TIM_TypeDef *regs;
	uint32_t clk, total_ticks, psc, arr;

	if (number < 2 || number > 4 || freq_hz == 0)
		return 0;

	timer_disable_irq(number);
	timer_power_on(number);

	regs = tim_regs(number);
	if (regs == (TIM_TypeDef *)0)
		return 0;

	timer_reset_regs(regs);

	clk = timer_get_clk();
	total_ticks = clk / freq_hz;
	if (total_ticks < 2)
		total_ticks = 2;

	psc = (total_ticks + 65535UL) / 65536UL;
	if (psc == 0)
		psc = 1;
	if (psc > 65536UL)
		psc = 65536UL;

	arr = (total_ticks / psc);
	if (arr > 65536UL)
		arr = 65536UL;
	arr = (arr > 0) ? (arr - 1) : 1;

	timer_callbacks[number] = 0;
	timer_arr_cache[number] = arr;

	regs->PSC = (uint16_t)(psc - 1);
	regs->ARR = (uint16_t)arr;
	regs->CR1 |= TIM_CR1_ARPE;
	regs->EGR = TIM_EGR_UG;
	regs->SR = 0;
	regs->CR1 |= TIM_CR1_CEN;

	return arr;
}

void timer_pwm_set(int number, int channel, uint32_t value)
{
	TIM_TypeDef *regs = tim_regs(number);
	if (regs == (TIM_TypeDef *)0 || channel < 1 || channel > 4)
		return;

	uint32_t arr = timer_arr_cache[number];
	if (value > arr)
		value = arr;

	switch (channel)
	{
		case 1:
			regs->CCR1 = (uint16_t)value;
			regs->CCMR1 = (regs->CCMR1 & ~(TIM_CCMR1_OC1M | TIM_CCMR1_CC1S))
			            | (6UL << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE;
			regs->CCER |= TIM_CCER_CC1E;
			break;
		case 2:
			regs->CCR2 = (uint16_t)value;
			regs->CCMR1 = (regs->CCMR1 & ~(TIM_CCMR1_OC2M | TIM_CCMR1_CC2S))
			            | (6UL << TIM_CCMR1_OC2M_Pos) | TIM_CCMR1_OC2PE;
			regs->CCER |= TIM_CCER_CC2E;
			break;
		case 3:
			regs->CCR3 = (uint16_t)value;
			regs->CCMR2 = (regs->CCMR2 & ~(TIM_CCMR2_OC3M | TIM_CCMR2_CC3S))
			            | (6UL << TIM_CCMR2_OC3M_Pos) | TIM_CCMR2_OC3PE;
			regs->CCER |= TIM_CCER_CC3E;
			break;
		case 4:
			regs->CCR4 = (uint16_t)value;
			regs->CCMR2 = (regs->CCMR2 & ~(TIM_CCMR2_OC4M | TIM_CCMR2_CC4S))
			            | (6UL << TIM_CCMR2_OC4M_Pos) | TIM_CCMR2_OC4PE;
			regs->CCER |= TIM_CCER_CC4E;
			break;
	}
}

void timer_pwm_set_u16(int number, int channel, uint16_t duty)
{
	if (number < 2 || number > 4)
		return;
	uint32_t arr = timer_arr_cache[number];
	uint32_t val = ((uint32_t)duty * arr + 32767UL) / 65535UL;
	timer_pwm_set(number, channel, val);
}

void timer_disable(int number)
{
	TIM_TypeDef *regs;
	
	timer_disable_irq(number);

	regs = tim_regs(number);
	if (regs != (TIM_TypeDef *)0)
	{
		regs->CR1 &= ~0x03FF;
	}

	timer_callbacks[number] = 0;
	timer_arr_cache[number] = 0;

	timer_power_off(number);
}
