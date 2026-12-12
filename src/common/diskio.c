#ifdef USE_FATFS

#include "ff.h"
#include "diskio.h"
#include "spi_sd.h"

#define DEV_SD  0

static DSTATUS sd_stat = STA_NOINIT;

DSTATUS disk_status(BYTE pdrv)
{
	if (pdrv != DEV_SD)
		return STA_NOINIT;
	return sd_stat;
}

DSTATUS disk_initialize(BYTE pdrv)
{
	if (pdrv != DEV_SD)
		return STA_NOINIT;

	if (spi_sd_init() == SD_OK)
		sd_stat &= ~STA_NOINIT;
	else
		sd_stat = STA_NOINIT;

	return sd_stat;
}

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count)
{
	if (pdrv != DEV_SD || (sd_stat & STA_NOINIT))
		return RES_NOTRDY;

	if (spi_sd_read_sectors(buff, (uint32_t)sector, (uint32_t)count) == SD_OK)
		return RES_OK;

	return RES_ERROR;
}

#if FF_FS_READONLY == 0
DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count)
{
	if (pdrv != DEV_SD || (sd_stat & STA_NOINIT))
		return RES_NOTRDY;

	if (spi_sd_write_sectors(buff, (uint32_t)sector, (uint32_t)count) == SD_OK)
		return RES_OK;

	return RES_ERROR;
}
#endif

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff)
{
	if (pdrv != DEV_SD || (sd_stat & STA_NOINIT))
		return RES_NOTRDY;

	switch (cmd)
	{
		case CTRL_SYNC:
			return RES_OK;

		case GET_SECTOR_COUNT:
			*(LBA_t *)buff = (LBA_t)spi_sd_get_sector_count();
			return RES_OK;

		case GET_SECTOR_SIZE:
			*(WORD *)buff = 512;
			return RES_OK;

		case GET_BLOCK_SIZE:
			*(DWORD *)buff = 1;
			return RES_OK;
	}

	return RES_PARERR;
}

DWORD get_fattime(void)
{
	return ((DWORD)(2026 - 1980) << 25) | ((DWORD)1 << 21) | ((DWORD)1 << 16);
}

#endif
