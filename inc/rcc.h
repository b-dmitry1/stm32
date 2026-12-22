#ifndef RCC_H
#define RCC_H

#define XTAL_4MHZ	4000000
#define XTAL_8MHZ	8000000
#define XTAL_12MHZ	12000000
#define XTAL_16MHZ	16000000
#define XTAL_25MHZ	25000000

extern int sysclk;
extern int ahbclk;
extern int apb1clk;
extern int apb2clk;
extern int apb3clk;
extern int apb4clk;
extern int apb1timclk;
extern int apb2timclk;
extern int adcclk;
extern int usbclk;
extern int ltdcclk;
extern int sdramclk;
extern int perclk;
extern int i2cclk;
extern int canclk;
extern int xtal_hz;

#ifdef __cplusplus
extern "C" {
#endif

void rcc_high_performance(int hse_freq);

#ifdef __cplusplus
}
#endif

#endif
