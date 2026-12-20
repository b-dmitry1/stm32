#include "board.h"

static GPIO_TypeDef *gpio(pin_t pin)
{
	return (GPIO_TypeDef *)(((unsigned long)GPIOA) + GPIO_PORT(pin) * (((unsigned long)GPIOB) - ((unsigned long)GPIOA)));
}

void pin_conf(pin_t pin, int func, int mode, int type, int pull, int speed)
{
	GPIO_TypeDef *g = gpio(pin);
	int pinn = GPIO_PIN(pin);
	RCC->AHB1ENR |= 1 << GPIO_PORT(pin);
	if (pinn < 8)
		g->AFR[0] = (g->AFR[0] & (~(15ul << (pinn * 4)))) | (func << (pinn * 4ul));
	else
		g->AFR[1] = (g->AFR[1] & (~(15ul << ((pinn - 8) * 4)))) | (func << ((pinn - 8) * 4ul));
	g->OTYPER = (g->OTYPER & (~(1ul << pinn))) | (type << pinn);
	g->OSPEEDR = (g->PUPDR & (~(3ul << (pinn * 2)))) | (speed << (pinn * 2));
	g->MODER = (g->MODER & (~(3ul << (pinn * 2)))) | (mode << (pinn * 2));
	g->PUPDR = (g->PUPDR & (~(3ul << (pinn * 2)))) | (pull << (pinn * 2));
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
	g->MODER = (g->MODER & (~(3ul << (pin * 2)))) | (PIN_MODE_OUTPUT << (pin * 2));
}

void pin_dir_input(pin_t pin)
{
	GPIO_TypeDef *g = gpio(pin);
	g->MODER = (g->MODER & (~(3ul << (pin * 2)))) | (PIN_MODE_INPUT << (pin * 2));
}

void pin_select_alternate_fn(pin_t pin, int func)
{
	GPIO_TypeDef *g = gpio(pin);
	if (pin < 8)
		g->AFR[0] = (g->AFR[0] & (~(15ul << (pin * 4)))) | (func << (pin * 4ul));
	else
		g->AFR[1] = (g->AFR[1] & (~(15ul << ((pin - 8) * 4)))) | (func << ((pin - 8) * 4ul));
	g->MODER = (g->MODER & (~(3ul << (pin * 2)))) | (PIN_MODE_AF << (pin * 2));
}

void pin_high(pin_t pin)
{
	GPIO_TypeDef *g = gpio(pin);
	volatile unsigned long *bsrr = (volatile unsigned long *)&g->BSRRL;
	*bsrr = 1 << GPIO_PIN(pin);
}

void pin_low(pin_t pin)
{
	GPIO_TypeDef *g = gpio(pin);
	volatile unsigned long *bsrr = (volatile unsigned long *)&g->BSRRL;
	*bsrr = 1ul << (GPIO_PIN(pin) + 16);
}

void pin_set(pin_t pin, int value)
{
	GPIO_TypeDef *g = gpio(pin);
	volatile unsigned long *bsrr = (volatile unsigned long *)&g->BSRRL;
	if (value)
		*bsrr = 1 << GPIO_PIN(pin);
	else
		*bsrr = 1ul << (GPIO_PIN(pin) + 16);
}

int pin_get(pin_t pin)
{
	GPIO_TypeDef *g = gpio(pin);
	return (g->IDR & (1 << GPIO_PIN(pin))) != 0;
}
