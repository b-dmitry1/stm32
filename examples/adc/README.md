# UART example

This is a "printf" via UART demo.

In this example UART1 is set to 115200 bps.

The UART should work with different crystal frequences. In this example I used 16 MHz external crystal oscillator (HSE).
If you wish to test it with an internal (8 or 16) MHz RC oscillator (HSI), comment out the following line:

```
	rcc_high_performance(XTAL_8MHZ);
```

Note that the "printf" function comsumes a lot of program memory and stack space.

### RS485 mode

To connect RS485 instead of RS232 just pass DE line's GPIO to "uart_open" function:

```
	#define RS485_DE	PORTA, 11

	uart_open(1, 115200, 8, NOPARITY, ONESTOPBIT, RS485_DE);
```

The driver will switch RS485 line direction automatically.

### RXD/TXD signals

I had to remove the automatic pin configuration from the "uart_open" function due to the wide variety of possible configuration options.
Alternative pin functions must now be selected manually before opening the port.

```
	pin_conf(PORTA,  9, 7, PIN_MODE_AF, PIN_TYPE_PUSHPULL, PIN_PULL_FLOAT, PIN_SPEED_HIGH);
	pin_conf(PORTA, 10, 7, PIN_MODE_AF, PIN_TYPE_PUSHPULL, PIN_PULL_UP, PIN_SPEED_HIGH);
```

Alternative function numbers can be found in the port assignment table in the datasheet.
