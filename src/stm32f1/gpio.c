#include "board.h"

static GPIO_TypeDef *gpio(pin_t pin)
{
	return (GPIO_TypeDef *)(((unsigned long)GPIOA) + GPIO_PORT(pin) * (((unsigned long)GPIOB) - ((unsigned long)GPIOA)));
}

void pin_conf(pin_t pin, int func, int mode, int type, int pull, int speed)
{
	GPIO_TypeDef *base = gpio(pin);
	unsigned int pinn = GPIO_PIN(pin);
	unsigned int speed_bits;
	unsigned int value = 0;

	(void)func;

	RCC->APB2ENR |= RCC_APB2ENR_IOPAEN << GPIO_PORT(pin);
	(void)RCC->APB2ENR;

	/* F1 speed encoding: 01 = 10 MHz, 10 = 2 MHz, 11 = 50 MHz */
	if (speed == PIN_SPEED_LOW)
		speed_bits = 2u;
	else if (speed == PIN_SPEED_MEDIUM)
		speed_bits = 1u;
	else
		speed_bits = 3u;

	switch (mode)
	{
		case PIN_MODE_INPUT:
			value = (pull == PIN_PULL_FLOAT) ? 4u : 8u;
			break;
		case PIN_MODE_OUTPUT:
			value = speed_bits | ((type == PIN_TYPE_OPENDRAIN) ? 4u : 0u);
			break;
		case PIN_MODE_AF:
			value = speed_bits | ((type == PIN_TYPE_OPENDRAIN) ? 12u : 8u);
			break;
		case PIN_MODE_ANALOG:
		default:
			value = 0;
			break;
	}

	if (pinn < 8)
		base->CRL = (base->CRL & ~(0x0Fu << (pinn * 4u))) | (value << (pinn * 4u));
	else
		base->CRH = (base->CRH & ~(0x0Fu << ((pinn - 8u) * 4u))) | (value << ((pinn - 8u) * 4u));

	if (mode == PIN_MODE_INPUT && pull != PIN_PULL_FLOAT)
		base->BSRR = (pull == PIN_PULL_UP) ? (1u << pinn) : (1u << (pinn + 16u));
}

void pin_conf_port(int port, int pinmask, int func, int mode, int type, int pull, int speed)
{
	int pin;
	for (pin = 0; pin < 16; pin++)
		if (pinmask & (1 << pin))
			pin_conf(MAKE_PIN(port, pin), func, mode, type, pull, speed);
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
		g->BSRR = (1u << pinn);
	else
		g->BSRR = ((1u << 16) << pinn);
}

int pin_get(pin_t pin)
{
	GPIO_TypeDef *g = gpio(pin);
	return (g->IDR & (1u << GPIO_PIN(pin))) ? 1 : 0;
}
