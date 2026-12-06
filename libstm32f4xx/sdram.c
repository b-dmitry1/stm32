#include "board.h"
#include "sdram.h"

#ifdef STM32F429_439xx

#define REFRESH_RATE    600UL

#ifdef STM32F4XX
#define FMC_Bank5_6_R   FMC_Bank5_6
#endif

static void sdram_cmd(unsigned int target_bank_mask, unsigned int mrd, unsigned int nrfs, unsigned int mode)
{
	FMC_Bank5_6_R->SDCMR = (mrd << 9UL) | (nrfs << 5UL) | target_bank_mask | (mode << 0UL);
	while (FMC_Bank5_6_R->SDSR & FMC_SDSR_BUSY);
}

static void sdram_wait(void)
{
	volatile int w;
	for (w = 0; w < 100000; w++);
}

void sdram_init_bank(int bank, int cas_latency, int burst_read, int data_width, int num_banks, int rows, int cols)
{
	unsigned int sdcr_common, sdcr_chip, sdtr_common, sdtr_chip, sdram_conf;
	unsigned int target_bank_mask = (bank == 2) ? FMC_SDCMR_CTB2 : FMC_SDCMR_CTB1;

	RCC->AHB3ENR |= RCC_AHB3ENR_FMCEN;
	(void)RCC->AHB3ENR;

#ifdef STM32H7XX
	FMC_Bank1_R->BTCR[0] |= FMC_BCR1_FMCEN;
#endif

	sdram_wait();

	sdcr_common = (1UL << 13) | (2UL << 10);
	if (burst_read)
		sdcr_common |= (1UL << 12);

	sdcr_chip = (cas_latency == 2) ? (2UL << 7) : (3UL << 7);

	switch (data_width)
	{
		case 8:  sdcr_chip |= (0UL << 4); break;
		case 32: sdcr_chip |= (2UL << 4); break;
		default: sdcr_chip |= (1UL << 4); break;
	}

	if (num_banks != 2)
		sdcr_chip |= (1UL << 6);

	switch (rows)
	{
		case 11: sdcr_chip |= (0UL << 2); break;
		case 12: sdcr_chip |= (1UL << 2); break;
		default: sdcr_chip |= (2UL << 2); break;
	}

	switch (cols)
	{
		case 8:  sdcr_chip |= (0UL << 0); break;
		case 10: sdcr_chip |= (2UL << 0); break;
		case 11: sdcr_chip |= (3UL << 0); break;
		default: sdcr_chip |= (1UL << 0); break;
	}

	sdtr_common = (1UL << 20) | (7UL << 12);

	sdtr_chip = (1UL << 24) | (1UL << 16) | (6UL << 4) | (1UL << 0);

	if (bank == 2)
	{
		FMC_Bank5_6_R->SDCR[0] = sdcr_common;
		FMC_Bank5_6_R->SDCR[1] = sdcr_chip;
		FMC_Bank5_6_R->SDTR[0] = sdtr_common;
		FMC_Bank5_6_R->SDTR[1] = sdtr_chip;
	}
	else
	{
		FMC_Bank5_6_R->SDCR[0] = sdcr_common | sdcr_chip;
		FMC_Bank5_6_R->SDTR[0] = sdtr_common | sdtr_chip;
	}

	sdram_cmd(target_bank_mask, 0, 1, 1);
	sdram_wait();

	sdram_cmd(target_bank_mask, 0, 1, 2);
	sdram_wait();

	sdram_cmd(target_bank_mask, 0, 8, 3);
	sdram_wait();

	sdram_conf = (1UL << 9) | ((cas_latency == 2) ? (2UL << 4) : (3UL << 4));
	sdram_cmd(target_bank_mask, sdram_conf, 1, 4);

	FMC_Bank5_6_R->SDRTR = (REFRESH_RATE << 1UL);

	sdram_wait();
}

#endif
