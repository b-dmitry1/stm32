#include "board.h"

static GPIO_TypeDef *gpio(pin_t pin)
{
	return (GPIO_TypeDef *)(((unsigned long)GPIOA) + GPIO_PORT(pin) * (((unsigned long)GPIOB) - ((unsigned long)GPIOA)));
}

void pin_conf(pin_t pin, int func, int mode, int type, int pull, int speed)
{
	GPIO_TypeDef *base = gpio(pin);
	unsigned int pinn = GPIO_PIN(pin);

	RCC->APB2ENR |= RCC_APB2ENR_IOPAEN << GPIO_PORT(pin);

	if (pinn < 8)
		base->CRL &= ~(0x0F << (pinn * 4ul));
	else
		base->CRH &= ~(0x0F << ((pinn - 8) * 4ul));
		
	switch (mode)
	{
		case PIN_MODE_INPUT:
			switch (pull)
			{
				case PIN_PULL_FLOAT:
					if (pinn < 8)
						base->CRL |= (4 << (pinn * 4ul));
					else
						base->CRH |= (4 << (pinn * 4ul));
					break;
				case PIN_PULL_UP:
					if (pinn < 8)
						base->CRL |= (8 << (pinn * 4ul));
					else
						base->CRH |= (8 << ((pinn - 8) * 4ul));
					base->BSRR = (1u << pinn);
					break;
				case PIN_PULL_DOWN:
					if (pinn < 8)
						base->CRL |= (8 << (pinn * 4ul));
					else
						base->CRH |= (8 << ((pinn - 8) * 4ul));
					base->BSRR = (1u << (pinn + 16));
					break;
			}
			break;
		case PIN_MODE_OUTPUT:
			switch (type)
			{
				case PIN_TYPE_PUSHPULL:
					if (pinn < 8)
						base->CRL |= (3 << (pinn * 4ul));
					else
						base->CRH |= (3 << ((pinn - 8) * 4ul));
					break;
				case PIN_TYPE_OPENDRAIN:
					if (pinn < 8)
						base->CRL |= (7 << (pinn * 4ul));
					else
						base->CRH |= (7 << ((pinn - 8) * 4ul));
					break;
			}
			break;
		case PIN_MODE_AF:
			if (pinn < 8)
				base->CRL |= (11 << (pinn * 4ul));
			else
				base->CRH |= (11 << ((pinn - 8) * 4ul));
			break;
		case PIN_MODE_ANALOG:
			break;
	}
}

void pin_conf_output(pin_t pin)
{
	pin_conf(pin, 0, PIN_MODE_OUTPUT, PIN_TYPE_PUSHPULL, PIN_PULL_FLOAT, PIN_SPEED_HIGH);
}

void pin_conf_opendrain(pin_t pin)
{
	pin_conf(pin, 0, PIN_MODE_OUTPUT, PIN_TYPE_OPENDRAIN, PIN_PULL_FLOAT, PIN_SPEED_HIGH);
}

void pin_conf_input_pullup(pin_t pin)
{
	pin_conf(pin, 0, PIN_MODE_INPUT, PIN_TYPE_PUSHPULL, PIN_PULL_UP, PIN_SPEED_LOW);
}

void pin_conf_input_float(pin_t pin)
{
	pin_conf(pin, 0, PIN_MODE_INPUT, PIN_TYPE_PUSHPULL, PIN_PULL_FLOAT, PIN_SPEED_LOW);
}

void pin_conf_input_pulldown(pin_t pin)
{
	pin_conf(pin, 0, PIN_MODE_INPUT, PIN_TYPE_PUSHPULL, PIN_PULL_DOWN, PIN_SPEED_LOW);
}

void pin_conf_analog(pin_t pin)
{
	pin_conf(pin, 0, PIN_MODE_ANALOG, PIN_TYPE_PUSHPULL, PIN_PULL_FLOAT, PIN_SPEED_LOW);
}

void pin_dir_output(pin_t pin)
{
	GPIO_TypeDef *g = gpio(pin);
	unsigned int pinn = GPIO_PIN(pin);
	if (pinn < 8)
		g->CRL = (g->CRL & ~(0x0F << (pinn * 4ul))) | (3 << (pinn * 4ul));
	else
		g->CRH = (g->CRH & ~(0x0F << ((pinn - 8) * 4ul))) | (3 << ((pinn - 8) * 4ul));
}

void pin_dir_input(pin_t pin)
{
	GPIO_TypeDef *g = gpio(pin);
	unsigned int pinn = GPIO_PIN(pin);
	if (pinn < 8)
		g->CRL = (g->CRL & ~(0x0F << (pinn * 4ul))) | (8 << (pinn * 4ul));
	else
		g->CRH = (g->CRH & ~(0x0F << ((pinn - 8) * 4ul))) | (8 << ((pinn - 8) * 4ul));
}

void pin_select_alternate_fn(pin_t pin, int func)
{
	GPIO_TypeDef *g = gpio(pin);
	unsigned int pinn = GPIO_PIN(pin);
	if (pinn < 8)
		g->CRL = (g->CRL & ~(0x0F << (pinn * 4ul))) | (11 << (pinn * 4ul));
	else
		g->CRH = (g->CRH & ~(0x0F << ((pinn - 8) * 4ul))) | (11 << ((pinn - 8) * 4ul));
}

void pin_high(pin_t pin)
{
	GPIO_TypeDef *g = gpio(pin);
	g->BSRR = (1u << GPIO_PIN(pin));
}

void pin_low(pin_t pin)
{
	GPIO_TypeDef *g = gpio(pin);
	g->BSRR = ((1u << 16) << GPIO_PIN(pin));
}

void pin_set(pin_t pin, int value)
{
	GPIO_TypeDef *g = gpio(pin);
	unsigned int pinn = GPIO_PIN(pin);
	if (value)
		g->BSRR = (1u << GPIO_PIN(pinn));
	else
		g->BSRR = ((1u << 16) << GPIO_PIN(pinn));
}

int pin_get(pin_t pin)
{
	GPIO_TypeDef *g = gpio(pin);
	return (g->IDR & (1u << GPIO_PIN(pin))) ? 1 : 0;
}
