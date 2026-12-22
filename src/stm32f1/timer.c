#include "timer.h"

typedef struct
{
	TIM_TypeDef *regs;
	IRQn_Type irqn;
	volatile uint32_t *rcc_reg;
	uint32_t rcc_mask;
	int *bus_clk;
	uint8_t has_bdtr;
	uint8_t num_channels;
} tim_hw_desc_t;

static const tim_hw_desc_t tim_hw[8] =
{
	{ 0,    (IRQn_Type)0,   0,                  0,                  0,             0, 0 },
	{ TIM1, TIM1_UP_IRQn,   &RCC->APB2ENR,      RCC_APB2ENR_TIM1EN, &apb2timclk,   1, 4 },
	{ TIM2, TIM2_IRQn,      &RCC->APB1ENR,      RCC_APB1ENR_TIM2EN, &apb1timclk,   0, 4 },
	{ TIM3, TIM3_IRQn,      &RCC->APB1ENR,      RCC_APB1ENR_TIM3EN, &apb1timclk,   0, 4 },
	{ TIM4, TIM4_IRQn,      &RCC->APB1ENR,      RCC_APB1ENR_TIM4EN, &apb1timclk,   0, 4 },
#ifdef STM32F10X_CL
	{ TIM5, TIM5_IRQn,      &RCC->APB1ENR,      RCC_APB1ENR_TIM5EN, &apb1timclk,   0, 4 },
#else
	{ 0,    (IRQn_Type)0,   0,                  0,                  0,             0, 0 },
#endif
#ifdef STM32F10X_CL
	{ TIM6, TIM6_IRQn,      &RCC->APB1ENR,      RCC_APB1ENR_TIM6EN, &apb1timclk,   0, 0 },
#else
	{ 0,    (IRQn_Type)0,   0,                  0,                  0,             0, 0 },
#endif
#ifdef STM32F10X_CL
	{ TIM7, TIM7_IRQn,      &RCC->APB1ENR,      RCC_APB1ENR_TIM7EN, &apb1timclk,   0, 0 },
#else
	{ 0,    (IRQn_Type)0,   0,                  0,                  0,             0, 0 },
#endif
};

static void (*timer_callbacks[8])(void) = { 0 };
static uint16_t timer_arr_cache[8] = { 0 };

static inline const tim_hw_desc_t *get_tim_desc(int number)
{
	if (number < 1 || number > 7 || !tim_hw[number].regs)
		return 0;
	return &tim_hw[number];
}

static inline uint32_t get_tim_clk(const tim_hw_desc_t *hw)
{
	return (uint32_t)(*hw->bus_clk);
}

static inline void timer_irq(int number)
{
	TIM_TypeDef *regs = tim_hw[number].regs;
	if (regs && (regs->SR & TIM_SR_UIF))
	{
		regs->SR = ~TIM_SR_UIF;
		if (timer_callbacks[number] != 0)
			timer_callbacks[number]();
	}
}

void TIM1_UP_IRQHandler(void) { timer_irq(1); }
void TIM2_IRQHandler(void)    { timer_irq(2); }
void TIM3_IRQHandler(void)    { timer_irq(3); }
void TIM4_IRQHandler(void)    { timer_irq(4); }
#ifdef STM32F10X_CL
void TIM5_IRQHandler(void)    { timer_irq(5); }
#endif
#ifdef STM32F10X_CL
void TIM6_IRQHandler(void)    { timer_irq(6); }
#endif
#ifdef STM32F10X_CL
void TIM7_IRQHandler(void)    { timer_irq(7); }
#endif

void timer_enable_irq(int number)
{
	const tim_hw_desc_t *hw = get_tim_desc(number);
	if (hw)
		NVIC_EnableIRQ(hw->irqn);
}

void timer_disable_irq(int number)
{
	const tim_hw_desc_t *hw = get_tim_desc(number);
	if (hw)
		NVIC_DisableIRQ(hw->irqn);
}

void timer_power_on(int number)
{
	const tim_hw_desc_t *hw = get_tim_desc(number);
	if (hw)
	{
		*hw->rcc_reg |= hw->rcc_mask;
		(void)*hw->rcc_reg;
	}
}

void timer_power_off(int number)
{
	const tim_hw_desc_t *hw = get_tim_desc(number);
	if (hw)
		*hw->rcc_reg &= ~hw->rcc_mask;
}

static void timer_reset_regs(const tim_hw_desc_t *hw)
{
	TIM_TypeDef *regs = hw->regs;
	regs->CR1 = 0;
	regs->CR2 = 0;
	regs->DIER = 0;
	if (hw->num_channels > 0)
	{
		regs->SMCR = 0;
		regs->CCMR1 = 0;
		regs->CCMR2 = 0;
		regs->CCER = 0;
	}
	if (hw->has_bdtr)
		regs->BDTR = 0;
	regs->SR = 0;
}

void timer_init_periodic_ns(int number, unsigned long long period_ns, void (*callback)(void))
{
	const tim_hw_desc_t *hw = get_tim_desc(number);
	if (!hw)
		return;

	timer_disable_irq(number);
	timer_power_on(number);
	timer_reset_regs(hw);

	if (period_ns == 0)
		return;

	unsigned long long clk = (unsigned long long)get_tim_clk(hw);
	unsigned long long v = (period_ns * clk) / 1000000000ULL;
	if (v == 0)
		v = 1;

	uint32_t psc = (uint32_t)((v + 65534ULL) / 65535ULL);
	if (psc > 65536UL)
		psc = 65536UL;

	uint32_t arr = (uint32_t)(v / psc);
	if (arr == 0)
		arr = 1;

	TIM_TypeDef *regs = hw->regs;
	timer_callbacks[number] = callback;
	timer_arr_cache[number] = (uint16_t)(arr - 1);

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
	const tim_hw_desc_t *hw = get_tim_desc(number);
	if (!hw || hw->num_channels == 0 || freq_hz == 0)
		return 0;

	timer_disable_irq(number);
	timer_power_on(number);
	timer_reset_regs(hw);

	uint32_t clk = get_tim_clk(hw);
	uint32_t total_ticks = clk / freq_hz;
	if (total_ticks < 2)
		total_ticks = 2;

	uint32_t psc = (total_ticks + 65535UL) / 65536UL;
	if (psc == 0)
		psc = 1;
	if (psc > 65536UL)
		psc = 65536UL;

	uint32_t arr = (total_ticks / psc) - 1;
	if (arr == 0)
		arr = 1;

	TIM_TypeDef *regs = hw->regs;
	timer_callbacks[number] = 0;
	timer_arr_cache[number] = (uint16_t)arr;

	regs->PSC = (uint16_t)(psc - 1);
	regs->ARR = (uint16_t)arr;
	regs->CR1 |= TIM_CR1_ARPE;

	if (hw->has_bdtr)
		regs->BDTR |= TIM_BDTR_MOE;

	regs->EGR = TIM_EGR_UG;
	regs->SR = 0;
	regs->CR1 |= TIM_CR1_CEN;

	return arr;
}

void timer_pwm_set(int number, int channel, uint32_t value)
{
	const tim_hw_desc_t *hw = get_tim_desc(number);
	if (!hw || channel < 1 || channel > hw->num_channels)
		return;

	TIM_TypeDef *regs = hw->regs;
	uint16_t arr = timer_arr_cache[number];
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
	if (number < 1 || number > 7)
		return;
	uint32_t arr = timer_arr_cache[number];
	uint32_t val = ((uint32_t)duty * arr + 32767UL) / 65535UL;
	timer_pwm_set(number, channel, val);
}

void timer_disable(int number)
{
	const tim_hw_desc_t *hw = get_tim_desc(number);
	if (!hw)
		return;

	timer_disable_irq(number);
	timer_reset_regs(hw);
	timer_callbacks[number] = 0;
	timer_arr_cache[number] = 0;
	timer_power_off(number);
}
