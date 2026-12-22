ifeq ($(MCU),f103)
  FAMILY      := stm32f1
  CPU_FLAGS   := -mcpu=cortex-m3 -mthumb -mfloat-abi=soft
  DEFINES     := -DSTM32F1 -DSTM32F103xB -DSTM32F10X_MD
  LD_SCRIPT   ?= $(LIB_ROOT)/ld/stm32f103c8.ld
  RTOS_PORT   := ARM_CM3
else ifeq ($(MCU),f105)
  FAMILY      := stm32f1
  CPU_FLAGS   := -mcpu=cortex-m3 -mthumb -mfloat-abi=soft
  DEFINES     := -DSTM32F1 -DSTM32F105xB -DSTM32F10X_CL
  LD_SCRIPT   ?= $(LIB_ROOT)/ld/stm32f105rb.ld
  RTOS_PORT   := ARM_CM3
else ifeq ($(MCU),f401)
  FAMILY      := stm32f4
  CPU_FLAGS   := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
  DEFINES     := -DSTM32F4 -DSTM32F401xx
  LD_SCRIPT   ?= $(LIB_ROOT)/ld/stm32f401cc.ld
  RTOS_PORT   := ARM_CM4F
else ifeq ($(MCU),f407)
  FAMILY      := stm32f4
  CPU_FLAGS   := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
  DEFINES     := -DSTM32F4 -DSTM32F40_41xxx
  LD_SCRIPT   ?= $(LIB_ROOT)/ld/stm32f407ve.ld
  RTOS_PORT   := ARM_CM4F
else ifeq ($(MCU),f429)
  FAMILY      := stm32f4
  CPU_FLAGS   := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
  DEFINES     := -DSTM32F4 -DSTM32F429_439xx
  LD_SCRIPT   ?= $(LIB_ROOT)/ld/stm32f429ze.ld
  RTOS_PORT   := ARM_CM4F
else ifeq ($(MCU),h7b0)
  FAMILY      := stm32h7
  CPU_FLAGS   := -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard
  DEFINES     := -DSTM32H7 -DSTM32H7B0xx
  LD_SCRIPT   ?= $(LIB_ROOT)/ld/stm32h7b0vb.ld
  RTOS_PORT   := ARM_CM7/r0p1
else ifeq ($(MCU),h743)
  FAMILY      := stm32h7
  CPU_FLAGS   := -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard
  DEFINES     := -DSTM32H7 -DSTM32H743xx
  LD_SCRIPT   ?= $(LIB_ROOT)/ld/stm32h743ii.ld
  RTOS_PORT   := ARM_CM7/r0p1
else ifeq ($(MCU),h750)
  FAMILY      := stm32h7
  CPU_FLAGS   := -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard
  DEFINES     := -DSTM32H7 -DSTM32H750xx
  LD_SCRIPT   ?= $(LIB_ROOT)/ld/stm32h750ib.ld
  RTOS_PORT   := ARM_CM7/r0p1
else
  $(error Unknown MCU=$(MCU). Supported: f103, f105, f401, f407, f429, h7b0, h743, h750)
endif
