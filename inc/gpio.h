#ifndef GPIO_H
#define GPIO_H

#define PA0                  0x00u
#define PA1                  0x01u
#define PA2                  0x02u
#define PA3                  0x03u
#define PA4                  0x04u
#define PA5                  0x05u
#define PA6                  0x06u
#define PA7                  0x07u
#define PA8                  0x08u
#define PA9                  0x09u
#define PA10                 0x0Au
#define PA11                 0x0Bu
#define PA12                 0x0Cu
#define PA13                 0x0Du
#define PA14                 0x0Eu
#define PA15                 0x0Fu
#define PB0                  0x10u
#define PB1                  0x11u
#define PB2                  0x12u
#define PB3                  0x13u
#define PB4                  0x14u
#define PB5                  0x15u
#define PB6                  0x16u
#define PB7                  0x17u
#define PB8                  0x18u
#define PB9                  0x19u
#define PB10                 0x1Au
#define PB11                 0x1Bu
#define PB12                 0x1Cu
#define PB13                 0x1Du
#define PB14                 0x1Eu
#define PB15                 0x1Fu
#define PC0                  0x20u
#define PC1                  0x21u
#define PC2                  0x22u
#define PC3                  0x23u
#define PC4                  0x24u
#define PC5                  0x25u
#define PC6                  0x26u
#define PC7                  0x27u
#define PC8                  0x28u
#define PC9                  0x29u
#define PC10                 0x2Au
#define PC11                 0x2Bu
#define PC12                 0x2Cu
#define PC13                 0x2Du
#define PC14                 0x2Eu
#define PC15                 0x2Fu
#define PD0                  0x30u
#define PD1                  0x31u
#define PD2                  0x32u
#define PD3                  0x33u
#define PD4                  0x34u
#define PD5                  0x35u
#define PD6                  0x36u
#define PD7                  0x37u
#define PD8                  0x38u
#define PD9                  0x39u
#define PD10                 0x3Au
#define PD11                 0x3Bu
#define PD12                 0x3Cu
#define PD13                 0x3Du
#define PD14                 0x3Eu
#define PD15                 0x3Fu
#define PE0                  0x40u
#define PE1                  0x41u
#define PE2                  0x42u
#define PE3                  0x43u
#define PE4                  0x44u
#define PE5                  0x45u
#define PE6                  0x46u
#define PE7                  0x47u
#define PE8                  0x48u
#define PE9                  0x49u
#define PE10                 0x4Au
#define PE11                 0x4Bu
#define PE12                 0x4Cu
#define PE13                 0x4Du
#define PE14                 0x4Eu
#define PE15                 0x4Fu
#define PF0                  0x50u
#define PF1                  0x51u
#define PF2                  0x52u
#define PF3                  0x53u
#define PF4                  0x54u
#define PF5                  0x55u
#define PF6                  0x56u
#define PF7                  0x57u
#define PF8                  0x58u
#define PF9                  0x59u
#define PF10                 0x5Au
#define PF11                 0x5Bu
#define PF12                 0x5Cu
#define PF13                 0x5Du
#define PF14                 0x5Eu
#define PF15                 0x5Fu
#define PG0                  0x60u
#define PG1                  0x61u
#define PG2                  0x62u
#define PG3                  0x63u
#define PG4                  0x64u
#define PG5                  0x65u
#define PG6                  0x66u
#define PG7                  0x67u
#define PG8                  0x68u
#define PG9                  0x69u
#define PG10                 0x6Au
#define PG11                 0x6Bu
#define PG12                 0x6Cu
#define PG13                 0x6Du
#define PG14                 0x6Eu
#define PG15                 0x6Fu
#define PH0                  0x70u
#define PH1                  0x71u
#define PH2                  0x72u
#define PH3                  0x73u
#define PH4                  0x74u
#define PH5                  0x75u
#define PH6                  0x76u
#define PH7                  0x77u
#define PH8                  0x78u
#define PH9                  0x79u
#define PH10                 0x7Au
#define PH11                 0x7Bu
#define PH12                 0x7Cu
#define PH13                 0x7Du
#define PH14                 0x7Eu
#define PH15                 0x7Fu
#define PI0                  0x80u
#define PI1                  0x81u
#define PI2                  0x82u
#define PI3                  0x83u
#define PI4                  0x84u
#define PI5                  0x85u
#define PI6                  0x86u
#define PI7                  0x87u
#define PI8                  0x88u
#define PI9                  0x89u
#define PI10                 0x8Au
#define PI11                 0x8Bu
#define PI12                 0x8Cu
#define PI13                 0x8Du
#define PI14                 0x8Eu
#define PI15                 0x8Fu
#define PJ0                  0x90u
#define PJ1                  0x91u
#define PJ2                  0x92u
#define PJ3                  0x93u
#define PJ4                  0x94u
#define PJ5                  0x95u
#define PJ6                  0x96u
#define PJ7                  0x97u
#define PJ8                  0x98u
#define PJ9                  0x99u
#define PJ10                 0x9Au
#define PJ11                 0x9Bu
#define PJ12                 0x9Cu
#define PJ13                 0x9Du
#define PJ14                 0x9Eu
#define PJ15                 0x9Fu
#define PK0                  0xA0u
#define PK1                  0xA1u
#define PK2                  0xA2u
#define PK3                  0xA3u
#define PK4                  0xA4u
#define PK5                  0xA5u
#define PK6                  0xA6u
#define PK7                  0xA7u
#define PK8                  0xA8u
#define PK9                  0xA9u
#define PK10                 0xAAu
#define PK11                 0xABu
#define PK12                 0xACu
#define PK13                 0xADu
#define PK14                 0xAEu
#define PK15                 0xAFu
#define PL0                  0xB0u
#define PL1                  0xB1u
#define PL2                  0xB2u
#define PL3                  0xB3u
#define PL4                  0xB4u
#define PL5                  0xB5u
#define PL6                  0xB6u
#define PL7                  0xB7u
#define PL8                  0xB8u
#define PL9                  0xB9u
#define PL10                 0xBAu
#define PL11                 0xBBu
#define PL12                 0xBCu
#define PL13                 0xBDu
#define PL14                 0xBEu
#define PL15                 0xBFu
#define PM0                  0xC0u
#define PM1                  0xC1u
#define PM2                  0xC2u
#define PM3                  0xC3u
#define PM4                  0xC4u
#define PM5                  0xC5u
#define PM6                  0xC6u
#define PM7                  0xC7u
#define PM8                  0xC8u
#define PM9                  0xC9u
#define PM10                 0xCAu
#define PM11                 0xCBu
#define PM12                 0xCCu
#define PM13                 0xCDu
#define PM14                 0xCEu
#define PM15                 0xCFu
#define PN0                  0xD0u
#define PN1                  0xD1u
#define PN2                  0xD2u
#define PN3                  0xD3u
#define PN4                  0xD4u
#define PN5                  0xD5u
#define PN6                  0xD6u
#define PN7                  0xD7u
#define PN8                  0xD8u
#define PN9                  0xD9u
#define PN10                 0xDAu
#define PN11                 0xDBu
#define PN12                 0xDCu
#define PN13                 0xDDu
#define PN14                 0xDEu
#define PN15                 0xDFu
#define PO0                  0xE0u
#define PO1                  0xE1u
#define PO2                  0xE2u
#define PO3                  0xE3u
#define PO4                  0xE4u
#define PO5                  0xE5u
#define PO6                  0xE6u
#define PO7                  0xE7u
#define PO8                  0xE8u
#define PO9                  0xE9u
#define PO10                 0xEAu
#define PO11                 0xEBu
#define PO12                 0xECu
#define PO13                 0xEDu
#define PO14                 0xEEu
#define PO15                 0xEFu
#define PIN_NONE             0xFFu

#define PORTA                0
#define PORTB                1
#define PORTC                2
#define PORTD                3
#define PORTE                4
#define PORTF                5
#define PORTG                6
#define PORTH                7
#define PORTI                8
#define PORTJ                9
#define PORTK                10
#define PORTL                11
#define PORTM                12
#define PORTN                13
#define PORTO                14

#define PIN_MODE_INPUT       0x00
#define PIN_MODE_OUTPUT      0x01
#define PIN_MODE_AF          0x02
#define PIN_MODE_ANALOG      0x03

#define PIN_TYPE_PUSHPULL    0x00
#define PIN_TYPE_OPENDRAIN   0x01

#define PIN_SPEED_LOW        0x00
#define PIN_SPEED_MEDIUM     0x01
#define PIN_SPEED_HIGH       0x02
#define PIN_SPEED_VERYHIGH   0x03

#define PIN_PULL_FLOAT       0x00
#define PIN_PULL_UP          0x01
#define PIN_PULL_DOWN        0x02

#define MAKE_PIN(port, pin)  ((pin_t)((port) * 16 + (pin)))

#define GPIO_PIN(pin)        (((unsigned int)(pin)) & 0x0F)
#define GPIO_PORT(pin)       (((unsigned int)(pin)) >> 4)

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char pin_t;

// Pin configuration functions
void pin_conf(pin_t pin, int func, int mode, int type, int pull, int speed);
void pin_conf_port(int port, int pinmask, int func, int mode, int type, int pull, int speed);

void pin_conf_output(pin_t pin);
void pin_conf_opendrain(pin_t pin);
void pin_conf_input_pullup(pin_t pin);
void pin_conf_input_float(pin_t pin);
void pin_conf_input_pulldown(pin_t pin);
void pin_conf_analog(pin_t pin);

// Set mode of pre-configured pin
void pin_dir_output(pin_t pin);
void pin_dir_input(pin_t pin);
void pin_select_alternate_fn(pin_t pin, int func);

// Get / set pin's value
void pin_high(pin_t pin);
void pin_low(pin_t pin);
void pin_set(pin_t pin, int value);
int  pin_get(pin_t pin);

#ifdef __cplusplus
}
#endif

#endif
