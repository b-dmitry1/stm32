#include <stdio.h>
#include <string.h>
#include "board.h"
#include "spi_sd.h"

#define CMD0    (0)         // GO_IDLE_STATE
#define CMD1    (1)         // SEND_OP_COND (MMC)
#define ACMD41  (0x80 + 41) // SEND_OP_COND (SDC)
#define CMD8    (8)         // SEND_IF_COND
#define CMD9    (9)         // SEND_CSD
#define CMD12   (12)        // STOP_TRANSMISSION
#define CMD16   (16)        // SET_BLOCKLEN
#define CMD17   (17)        // READ_SINGLE_BLOCK
#define CMD18   (18)        // READ_MULTIPLE_BLOCK
#define CMD23   (23)        // SET_BLOCK_COUNT
#define ACMD23  (0x80 + 23) // SET_WR_BLK_ERASE_COUNT
#define CMD24   (24)        // WRITE_BLOCK
#define CMD25   (25)        // WRITE_MULTIPLE_BLOCK
#define CMD55   (55)        // APP_CMD
#define CMD58   (58)        // READ_OCR

static int sd_spi_port = 1;
static int sd_cs_port  = -1;
static int sd_cs_pin   = -1;
static int sd_card_type = SD_TYPE_NONE;

#ifdef STM32H7
__attribute__((section(".axi_ram"), aligned(32))) static uint8_t sd_dma_sector[512];
#endif

static uint8_t sd_crc7(const uint8_t *data, int len)
{
	uint8_t crc = 0;
	for (int i = 0; i < len; i++)
	{
		uint8_t d = data[i];
		for (int b = 0; b < 8; b++)
		{
			crc <<= 1;
			if (((d ^ crc) & 0x80) != 0)
				crc ^= 0x09;
			d <<= 1;
		}
	}
	return (crc << 1) | 1U;
}

static inline void sd_cs_low(void)
{
	for (int w = 0; w < 5; w++)
		if (sd_cs_port >= 0)
			pin_low(sd_cs_port, sd_cs_pin);
}

static inline void sd_cs_high(void)
{
	for (int w = 0; w < 5; w++)
		if (sd_cs_port >= 0)
			pin_high(sd_cs_port, sd_cs_pin);
}

static uint8_t sd_spi_rw(uint8_t tx)
{
	uint8_t rx = 0xFF;
	if (tx == 0xFF)
		spi_transfer(sd_spi_port, SPI_NOCS, 0, 0, &rx, 1, 0);
	else
		spi_transfer(sd_spi_port, SPI_NOCS, &tx, 1, 0, 0, 0);
	return rx;
}

static int sd_wait_ready(uint32_t max_tries)
{
	uint8_t resp;
	while (max_tries--)
	{
		resp = sd_spi_rw(0xFF);
		if (resp == 0xFF)
			return 1;
	}
	return 0;
}

static void sd_deselect(void)
{
	sd_cs_high();
	sd_spi_rw(0xFF);
}

static int sd_select(void)
{
	sd_cs_low();
	sd_spi_rw(0xFF);
	if (sd_wait_ready(500))
		return 1;
	sd_deselect();
	return 0;
}

static uint8_t sd_send_cmd(uint8_t cmd, uint32_t arg)
{
	uint8_t res;

	if (cmd & 0x80)
	{
		cmd &= 0x7F;
		res = sd_send_cmd(CMD55, 0);
		if (res > 1)
			return res;
	}

	if (cmd != CMD12)
	{
		sd_deselect();
		if (!sd_select())
		{
			res = 0xff;
			return 0xFF;
		}
	}

	uint8_t pkt[6];
	pkt[0] = 0x40 | cmd;
	pkt[1] = (uint8_t)(arg >> 24);
	pkt[2] = (uint8_t)(arg >> 16);
	pkt[3] = (uint8_t)(arg >> 8);
	pkt[4] = (uint8_t)(arg);
	pkt[5] = sd_crc7(pkt, 5);

	spi_transfer(sd_spi_port, SPI_NOCS, pkt, 6, 0, 0, 0);

	if (cmd == CMD12)
		sd_spi_rw(0xFF);

	for (int i = 0; i < 100; i++)
	{
		res = sd_spi_rw(0xFF);
		if (!(res & 0x80))
			break;
	}

	return res;
}

static int sd_recv_datablock(uint8_t *buf, uint32_t len)
{
	uint8_t token;
	uint32_t tries = 100000;

	do
	{
		token = sd_spi_rw(0xFF);
	} while ((token == 0xFF) && --tries);

	if (token != 0xFE)
		return 0;

#ifdef STM32H7
	if (len == 512U)
	{
		spi_transfer(sd_spi_port, SPI_NOCS, 0, 0, sd_dma_sector, 512U, 0);
		memcpy(buf, sd_dma_sector, 512U);
	}
	else
	{
		spi_transfer(sd_spi_port, SPI_NOCS, 0, 0, buf, len, 0);
	}
#else
	spi_transfer(sd_spi_port, SPI_NOCS, 0, 0, buf, len, 0);
#endif

	sd_spi_rw(0xFF);
	sd_spi_rw(0xFF);
	return 1;
}

static int sd_send_datablock(const uint8_t *buf, uint8_t token)
{
	if (!sd_wait_ready(50000))
		return 0;

	sd_spi_rw(token);
	if (token != 0xFD)
	{
		spi_transfer(sd_spi_port, SPI_NOCS, buf, 512, 0, 0, 0);
		sd_spi_rw(0xFF);
		sd_spi_rw(0xFF);

		uint8_t resp = sd_spi_rw(0xFF);
		if ((resp & 0x1F) != 0x05)
			return 0;
	}
	return 1;
}

void spi_sd_configure(int spi_port, int cs_port, int cs_pin)
{
	sd_spi_port = spi_port;
	sd_cs_port  = cs_port;
	sd_cs_pin   = cs_pin;
	sd_card_type = SD_TYPE_NONE;

	if (sd_cs_port >= 0)
	{
		pin_conf_output(sd_cs_port, sd_cs_pin);
		pin_high(sd_cs_port, sd_cs_pin);
	}
}

int spi_sd_get_type(void)
{
	return sd_card_type;
}

int spi_sd_init(void)
{
	uint8_t ocr[4];
	int type = SD_TYPE_NONE;

	sd_card_type = SD_TYPE_NONE;

	spi_open(sd_spi_port, 400000UL, 1);
	sd_cs_high();

	uint8_t dummy[10] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
	spi_transfer(sd_spi_port, SPI_NOCS, dummy, 10, 0, 0, 0);

	if (sd_send_cmd(CMD0, 0) == 1)
	{
		uint32_t timeout = 1000;
		uint32_t hcs = 0;

		if (sd_send_cmd(CMD8, 0x1AA) == 1)
		{
			spi_transfer(sd_spi_port, SPI_NOCS, 0, 0, ocr, 4, 0);
			if (ocr[2] == 0x01 && ocr[3] == 0xAA)
				hcs = (1UL << 30);
		}
		else
		{
			hcs = (1UL << 30);
		}

		if (sd_send_cmd(ACMD41, hcs) <= 1)
		{
			while (--timeout && sd_send_cmd(ACMD41, hcs));
			if (timeout && sd_send_cmd(CMD58, 0) == 0)
			{
				spi_transfer(sd_spi_port, SPI_NOCS, 0, 0, ocr, 4, 0);
				type = (ocr[0] & 0x40) ? SD_TYPE_SDHC : SD_TYPE_SD2;
				if (type != SD_TYPE_SDHC)
					sd_send_cmd(CMD16, 512);
			}
		}
		else
		{
			while (--timeout && sd_send_cmd(CMD1, 0));
			if (timeout && sd_send_cmd(CMD16, 512) == 0)
				type = SD_TYPE_MMC;
		}
	}

	sd_deselect();

	if (type == SD_TYPE_NONE)
		return SD_ERR_INIT;

	sd_card_type = type;

	spi_open(sd_spi_port, 16000000UL, 1);

	return SD_OK;
}

int spi_sd_read_sectors(uint8_t *buf, uint32_t sector, uint32_t count)
{
	if (sd_card_type == SD_TYPE_NONE || count == 0)
		return SD_ERR_READ;

	if (sd_card_type != SD_TYPE_SDHC)
		sector *= 512UL;

	if (count == 1)
	{
		if (sd_send_cmd(CMD17, sector) == 0 && sd_recv_datablock(buf, 512))
			count = 0;
	}
	else
	{
		if (sd_send_cmd(CMD18, sector) == 0)
		{
			do
			{
				if (!sd_recv_datablock(buf, 512))
					break;
				buf += 512;
			} while (--count);
			sd_send_cmd(CMD12, 0);
		}
	}

	sd_deselect();
	return (count == 0) ? SD_OK : SD_ERR_READ;
}

int spi_sd_write_sectors(const uint8_t *buf, uint32_t sector, uint32_t count)
{
	if (sd_card_type == SD_TYPE_NONE || count == 0)
		return SD_ERR_WRITE;

	if (sd_card_type != SD_TYPE_SDHC)
		sector *= 512UL;

	if (count == 1)
	{
		if (sd_send_cmd(CMD24, sector) == 0 && sd_send_datablock(buf, 0xFE))
			count = 0;
	}
	else
	{
		if (sd_card_type == SD_TYPE_SD1 || sd_card_type == SD_TYPE_SD2 || sd_card_type == SD_TYPE_SDHC)
			sd_send_cmd(ACMD23, count);

		if (sd_send_cmd(CMD25, sector) == 0)
		{
			do
			{
				if (!sd_send_datablock(buf, 0xFC))
					break;
				buf += 512;
			} while (--count);

			if (!sd_send_datablock(0, 0xFD))
				count = 1;
		}
	}

	sd_deselect();
	return (count == 0) ? SD_OK : SD_ERR_WRITE;
}

uint32_t spi_sd_get_sector_count(void)
{
	uint8_t csd[16];
	uint32_t sectors = 0;

	if (sd_send_cmd(CMD9, 0) == 0 && sd_recv_datablock(csd, 16))
	{
		if ((csd[0] >> 6) == 1)
		{
			uint32_t csize = csd[9] + ((uint32_t)csd[8] << 8) + ((uint32_t)(csd[7] & 0x3F) << 16) + 1UL;
			sectors = csize << 10;
		}
		else
		{
			uint8_t n = (csd[5] & 0x0F) + ((csd[10] & 0x80) >> 7) + ((csd[9] & 0x03) << 1) + 2;
			uint32_t csize = (csd[8] >> 6) + ((uint32_t)csd[7] << 2) + ((uint32_t)(csd[6] & 0x03) << 10) + 1UL;
			sectors = csize << (n - 9);
		}
	}

	sd_deselect();
	return sectors;
}
