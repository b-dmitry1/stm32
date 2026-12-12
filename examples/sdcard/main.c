#include <stdio.h>
#include <stdlib.h>
#include "board.h"
#include "spi_sd.h"
#include "ff.h"
#include "diskio.h"

#define RXD1		PORTA, 10
#define TXD1		PORTA, 9

#define SD_PORT		1
#define SD_CS		PORTC, 13
#define SD_MISO		PORTB, 4
#define SD_MOSI		PORTD, 7
#define SD_SCK		PORTB, 3

#ifdef STM32H7
__attribute__((section(".axi_ram"))) static FATFS fs;
#else
static FATFS fs; // No DMA
#endif

void list_root_files(void)
{
	DIR dir;
	FILINFO fno;
	LBA_t sectors;
	WORD sector_size;

	if (f_mount(&fs, "", 1) != FR_OK)
	{
		printf("SD mount failed!");
		return;
	}

	if (disk_ioctl(0, GET_SECTOR_COUNT, &sectors) == RES_OK)
		if (disk_ioctl(0, GET_SECTOR_SIZE, &sector_size) == RES_OK)
			printf("Sector size: %d bytes, card size: %d MB\n", sector_size, (int)(sectors * (uint64_t)sector_size / 1048576LLU));

	if (f_opendir(&dir, "/") == FR_OK)
	{
		while (f_readdir(&dir, &fno) == FR_OK && fno.fname[0] != 0)
		{
			if (fno.fattrib & AM_DIR)
				printf("%-12s <DIR>\n", fno.fname);
			else
				printf("%-12s %ld\n", fno.fname, fno.fsize);
		}
		f_closedir(&dir);
	}
}

int main(void)
{
	rcc_high_performance(XTAL_8MHZ);

#ifdef STM32F1XX
	pin_conf(TXD1, 0, PIN_MODE_AF, PIN_TYPE_PUSHPULL, PIN_PULL_FLOAT, PIN_SPEED_MEDIUM);
	pin_conf(RXD1, 0, PIN_MODE_INPUT, PIN_TYPE_PUSHPULL, PIN_PULL_UP, PIN_SPEED_MEDIUM);
#else
	pin_conf(TXD1, 7, PIN_MODE_AF, PIN_TYPE_PUSHPULL, PIN_PULL_FLOAT, PIN_SPEED_HIGH);
	pin_conf(RXD1, 7, PIN_MODE_AF, PIN_TYPE_PUSHPULL, PIN_PULL_UP, PIN_SPEED_HIGH);
#endif

	pin_conf(SD_SCK,  5, PIN_MODE_AF, PIN_TYPE_PUSHPULL, PIN_PULL_FLOAT, PIN_SPEED_LOW);
	pin_conf(SD_MISO, 5, PIN_MODE_AF, PIN_TYPE_PUSHPULL, PIN_PULL_UP,    PIN_SPEED_LOW);
	pin_conf(SD_MOSI, 5, PIN_MODE_AF, PIN_TYPE_PUSHPULL, PIN_PULL_FLOAT, PIN_SPEED_LOW);

	uart_open(1, 115200, 8, NOPARITY, ONESTOPBIT, NO485);

	// Disable I/O buffering
	setvbuf(stdin, NULL, _IONBF, 0);
	setvbuf(stdout, NULL, _IONBF, 0);
	setvbuf(stderr, NULL, _IONBF, 0);

	/* Print system clock values */
	printf("\n\n\nCLK = %d, AHB = %d, APB1 = %d, APB2 = %d\n", sysclk, ahbclk, apb1clk, apb2clk);

	spi_sd_configure(SD_PORT, SD_CS);

	list_root_files();

	while (1);
}
