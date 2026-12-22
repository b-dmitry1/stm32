#ifndef MPU_H
#define MPU_H

#define MPU_SIZE_32B        0x04UL
#define MPU_SIZE_64B        0x05UL
#define MPU_SIZE_128B       0x06UL
#define MPU_SIZE_256B       0x07UL
#define MPU_SIZE_512B       0x08UL
#define MPU_SIZE_1KB        0x09UL
#define MPU_SIZE_2KB        0x0AUL
#define MPU_SIZE_4KB        0x0BUL
#define MPU_SIZE_8KB        0x0CUL
#define MPU_SIZE_16KB       0x0DUL
#define MPU_SIZE_32KB       0x0EUL
#define MPU_SIZE_64KB       0x0FUL
#define MPU_SIZE_128KB      0x10UL
#define MPU_SIZE_256KB      0x11UL
#define MPU_SIZE_512KB      0x12UL
#define MPU_SIZE_1MB        0x13UL
#define MPU_SIZE_2MB        0x14UL
#define MPU_SIZE_4MB        0x15UL
#define MPU_SIZE_8MB        0x16UL
#define MPU_SIZE_16MB       0x17UL
#define MPU_SIZE_32MB       0x18UL
#define MPU_SIZE_64MB       0x19UL
#define MPU_SIZE_128MB      0x1AUL
#define MPU_SIZE_256MB      0x1BUL
#define MPU_SIZE_512MB      0x1CUL
#define MPU_SIZE_1GB        0x1DUL
#define MPU_SIZE_2GB        0x1EUL
#define MPU_SIZE_4GB        0x1FUL

#define MPU_MEM_WRITEBACK       ((1UL << 19) | (1UL << 17) | (1UL << 16) | (3UL << 24))
#define MPU_MEM_WRITETHROUGH    ((0UL << 19) | (1UL << 17) | (0UL << 16) | (3UL << 24))
#define MPU_MEM_NOCACHE         ((1UL << 19) | (0UL << 17) | (0UL << 16) | (3UL << 24))
#define MPU_MEM_NOACCESS        ((0UL << 19) | (0UL << 17) | (0UL << 16) | (0UL << 24))

#define MPU_EXEC_ALLOW          0UL
#define MPU_EXEC_NEVER          (1UL << 28)

#ifdef __cplusplus
extern "C" {
#endif

void mpu_enable(void);
void mpu_disable(void);

void mpu_config_region(int region, unsigned int base_addr, unsigned int size_code, unsigned int mem_type, unsigned int exec_flag);

#ifdef __cplusplus
}
#endif

#endif
