#include "board.h"
#include "mpu.h"

void mpu_disable(void)
{
	__DMB();
	SCB->SHCSR &= ~SCB_SHCSR_MEMFAULTENA_Msk;
	MPU->CTRL = 0;
	__DSB();
	__ISB();
}

void mpu_enable(void)
{
	__DMB();
	MPU->CTRL = MPU_CTRL_ENABLE_Msk | MPU_CTRL_PRIVDEFENA_Msk;
	SCB->SHCSR |= SCB_SHCSR_MEMFAULTENA_Msk;
	__DSB();
	__ISB();
}

void mpu_config_region(int region, unsigned int base_addr, unsigned int size_code, unsigned int mem_type, unsigned int exec_flag)
{
	if (region < 0 || region > 15)
		return;

	__DMB();
	MPU->RNR = region;
	MPU->RBAR = base_addr & MPU_RBAR_ADDR_Msk;
	MPU->RASR = exec_flag
	          | mem_type
	          | ((unsigned int)(size_code & 0x1FU) << MPU_RASR_SIZE_Pos)
	          | MPU_RASR_ENABLE_Msk;
	__DSB();
	__ISB();
}
