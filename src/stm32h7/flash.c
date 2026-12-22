#include "board.h"

#define FLASH_KEY1      0x45670123
#define FLASH_KEY2      0xCDEF89AB

#if defined(STM32H7B0xx)
/* H7B0 has 128-bit flash words and no PSIZE field */
#define FLASH_WRITE_BYTES   16u
#define FLASH_PSIZE_VALUE   0u
#else
/* H743/H750 support 32-bit programming via PSIZE = 10 */
#define FLASH_WRITE_BYTES   4u
#define FLASH_PSIZE_VALUE   (2UL << FLASH_CR_PSIZE_Pos)
#endif

#define FLASH_WRITE_WORDS   (FLASH_WRITE_BYTES / 4u)

#define FLASH_CLEAR_FLAGS   (FLASH_CCR_CLR_EOP | FLASH_CCR_CLR_WRPERR | \
                             FLASH_CCR_CLR_PGSERR | FLASH_CCR_CLR_STRBERR | \
                             FLASH_CCR_CLR_INCERR | FLASH_CCR_CLR_RDPERR | \
                             FLASH_CCR_CLR_RDSERR | FLASH_CCR_CLR_SNECCERR | \
                             FLASH_CCR_CLR_DBECCERR | FLASH_CCR_CLR_CRCEND | \
                             FLASH_CCR_CLR_CRCRDERR)

#ifdef FLASH_CCR_CLR_OPERR
#define FLASH_CLEAR_OPERR   FLASH_CCR_CLR_OPERR
#else
#define FLASH_CLEAR_OPERR   0u
#endif

#define FLASH_CLEAR_ALL     (FLASH_CLEAR_FLAGS | FLASH_CLEAR_OPERR)
#define FLASH_ERROR_FLAGS   (FLASH_SR_WRPERR | FLASH_SR_PGSERR | \
                             FLASH_SR_STRBERR | FLASH_SR_INCERR)

unsigned int get_flash_size(void)
{
	return (unsigned int)FLASH_SIZE;
}

void flash_unlock(void)
{
	FLASH->KEYR1 = FLASH_KEY1;
	FLASH->KEYR1 = FLASH_KEY2;
#ifdef DUAL_BANK
	FLASH->KEYR2 = FLASH_KEY1;
	FLASH->KEYR2 = FLASH_KEY2;
#endif
}

void flash_lock(void)
{
	FLASH->CR1 |= FLASH_CR_LOCK;
#ifdef DUAL_BANK
	FLASH->CR2 |= FLASH_CR_LOCK;
#endif
}

static void flash_wait_busy(int bank)
{
	volatile uint32_t *sr = bank ? &FLASH->SR2 : &FLASH->SR1;
	while (*sr & (FLASH_SR_BSY | FLASH_SR_QW | FLASH_SR_WBNE));
}

static void flash_erase_sector(unsigned int ofs)
{
	unsigned int bank = 0;
	unsigned int sector;

#ifdef DUAL_BANK
	if (FLASH_BANK_SIZE && ofs >= FLASH_BANK_SIZE)
	{
		bank = 1;
		ofs -= FLASH_BANK_SIZE;
	}
#endif
	sector = ofs / FLASH_SECTOR_SIZE;

	volatile uint32_t *cr = bank ? &FLASH->CR2 : &FLASH->CR1;
	volatile uint32_t *ccr = bank ? &FLASH->CCR2 : &FLASH->CCR1;

	flash_unlock();

	*ccr = FLASH_CLEAR_ALL;
	*cr &= ~(FLASH_CR_SNB | FLASH_CR_SER | FLASH_CR_PG | FLASH_CR_BER);
	*cr |= (sector << FLASH_CR_SNB_Pos) | FLASH_CR_SER;
#if !defined(STM32H7B0xx)
	*cr |= (2UL << FLASH_CR_PSIZE_Pos);
#endif
	*cr |= FLASH_CR_START;

	flash_wait_busy(bank);

	*cr &= ~FLASH_CR_SER;
	*ccr = FLASH_CLEAR_ALL;

	flash_lock();
}

void flash_erase_user(unsigned int offset, unsigned int size)
{
	unsigned int end = offset + size;
	unsigned int pos = offset;

	while (pos < end)
	{
		unsigned int bank = 0;
		unsigned int base = pos;
		(void)bank;
		unsigned int sector;
		unsigned int sec_start, sec_end;
		int dirty = 0;

#ifdef DUAL_BANK
		if (FLASH_BANK_SIZE && base >= FLASH_BANK_SIZE)
		{
			bank = 1;
			base -= FLASH_BANK_SIZE;
		}
#endif
		sector = base / FLASH_SECTOR_SIZE;
		sec_start = sector * FLASH_SECTOR_SIZE;
#ifdef DUAL_BANK
		if (bank)
			sec_start += FLASH_BANK_SIZE;
#endif
		sec_end = sec_start + FLASH_SECTOR_SIZE;
		if (sec_end > end)
			sec_end = end;

		for (unsigned int p = pos; p < sec_end; p += 4u)
		{
			if (*(const unsigned int *)(FLASH_START + p) != 0xFFFFFFFFu)
			{
				dirty = 1;
				break;
			}
		}

		if (dirty)
			flash_erase_sector(sec_start);

		pos = sec_end;
	}
}

static unsigned int flash_load_word(const unsigned char *src, unsigned int size, unsigned int pos)
{
	unsigned int value = 0;
	unsigned int b;

	for (b = 0; b < 4u; b++)
	{
		unsigned int idx = pos + b;
		unsigned int byte = (idx < size) ? src[idx] : 0xFFu;
		value |= byte << (b * 8u);
	}
	return value;
}

int flash_write(unsigned int offset, const void *data, unsigned int size)
{
	unsigned int bank = 0;
	unsigned int padded;
	unsigned int i, pos;
	const unsigned char *src = (const unsigned char *)data;
	const unsigned char *dst = (const unsigned char *)(FLASH_START + offset);
	int same = 1, clean = 1;

	if (size == 0)
		return 1;

	if ((offset % FLASH_WRITE_BYTES) != 0)
		return 0;

	padded = (size + FLASH_WRITE_BYTES - 1u) & ~(FLASH_WRITE_BYTES - 1u);

	for (i = 0; i < padded; i++)
	{
		unsigned char want = (i < size) ? src[i] : 0xFFu;

		if (dst[i] != 0xFFu)
			clean = 0;

		if (dst[i] != want)
			same = 0;
	}

	if (same)
		return 1;

	if (!clean)
		return 0;

#ifdef DUAL_BANK
	if (FLASH_BANK_SIZE && offset >= FLASH_BANK_SIZE)
		bank = 1;
#endif

	volatile uint32_t *cr = bank ? &FLASH->CR2 : &FLASH->CR1;
	volatile uint32_t *sr = bank ? &FLASH->SR2 : &FLASH->SR1;
	volatile uint32_t *ccr = bank ? &FLASH->CCR2 : &FLASH->CCR1;

	flash_unlock();

	*ccr = FLASH_CLEAR_ALL;
	*cr &= ~(FLASH_CR_SNB | FLASH_CR_SER | FLASH_CR_PG | FLASH_CR_BER);
#if !defined(STM32H7B0xx)
	*cr |= FLASH_PSIZE_VALUE;
#else
	(void)FLASH_PSIZE_VALUE;
#endif
	*cr |= FLASH_CR_PG;

	for (pos = 0; pos < padded; pos += FLASH_WRITE_BYTES)
	{
		volatile unsigned int *p = (volatile unsigned int *)(FLASH_START + offset + pos);
		unsigned int w;

		for (w = 0; w < FLASH_WRITE_WORDS; w++)
			p[w] = flash_load_word(src, size, pos + w * 4u);

		flash_wait_busy(bank);
	}

	*cr &= ~FLASH_CR_PG;

	int error = (*sr & FLASH_ERROR_FLAGS) != 0;

	*ccr = FLASH_CLEAR_ALL;

	flash_lock();

	return error ? 0 : 1;
}

void flash_read(unsigned int offset, void *data, unsigned int size)
{
	unsigned int i;
	const unsigned char *src = (const unsigned char *)(FLASH_START + offset);
	unsigned char *dst = (unsigned char *)data;

	for (i = 0; i < size; i++)
		*dst++ = *src++;
}
