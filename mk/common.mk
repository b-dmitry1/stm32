include $(LIB_ROOT)/mk/targets.mk

PREFIX  ?= arm-none-eabi-
CC      := $(PREFIX)gcc
CXX     := $(PREFIX)g++
OBJCOPY := $(PREFIX)objcopy
SIZE    := $(PREFIX)size

#BUILD_DIR := build/$(MCU)
BUILD_DIR := bin
#OBJ_DIR   := $(BUILD_DIR)/obj
OBJ_DIR   := bin

LOCAL_SRCS := $(wildcard *.c *.cpp)
HAL_SRCS   := $(wildcard $(LIB_ROOT)/src/common/*.c) \
              $(wildcard $(LIB_ROOT)/src/$(FAMILY)/*.c) \
              $(wildcard $(LIB_ROOT)/src/$(FAMILY)/*.cpp)

INC_DIRS := -I. -I$(LIB_ROOT)/inc -I$(LIB_ROOT)/inc/cmsis

ifeq ($(USE_RTOS),1)
  HAL_SRCS += $(wildcard $(LIB_ROOT)/third_party/FreeRTOS/*.c) \
              $(wildcard $(LIB_ROOT)/third_party/FreeRTOS/portable/GCC/$(RTOS_PORT)/*.c) \
              $(LIB_ROOT)/third_party/FreeRTOS/portable/MemMang/heap_4.c
  INC_DIRS += -I$(LIB_ROOT)/third_party/FreeRTOS/include \
              -I$(LIB_ROOT)/third_party/FreeRTOS/portable/GCC/$(RTOS_PORT)
  DEFINES  += -DUSE_FREERTOS
endif

ifeq ($(USE_FATFS),1)
  HAL_SRCS += $(wildcard $(LIB_ROOT)/third_party/ff16/source/*.c)
  INC_DIRS += -I$(LIB_ROOT)/third_party/ff16/source
  DEFINES  += -DUSE_FATFS
endif

HAL ?= 1

ifeq ($(HAL),1)
  ALL_SRCS := $(LOCAL_SRCS) $(HAL_SRCS)
else
  ALL_SRCS := $(LOCAL_SRCS)
endif

VPATH := $(sort $(dir $(ALL_SRCS)))

OBJS := $(addprefix $(OBJ_DIR)/, $(addsuffix .o, $(basename $(notdir $(ALL_SRCS)))))

CFLAGS   := $(CPU_FLAGS) $(DEFINES) $(INC_DIRS) -O2 -g -Wall -ffunction-sections -fdata-sections
CXXFLAGS := $(CFLAGS) -fno-exceptions -fno-rtti -fno-use-cxa-atexit
LDFLAGS  := $(CPU_FLAGS) -T$(LD_SCRIPT) -Wl,--gc-sections -Wl,-Map=$(BUILD_DIR)/firmware.map --specs=nano.specs

all: $(BUILD_DIR)/firmware.bin $(BUILD_DIR)/firmware.hex

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -s -c $< -o $@

$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -s -c $< -o $@

$(BUILD_DIR)/firmware.elf: $(OBJS)
	$(CXX) $(OBJS) $(LDFLAGS) -s -o $@
	$(SIZE) $@

$(BUILD_DIR)/firmware.bin: $(BUILD_DIR)/firmware.elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/firmware.hex: $(BUILD_DIR)/firmware.elf
	$(OBJCOPY) -O ihex $< $@

clean:
	rm -f bin/*.o bin/*.d bin/*.elf bin/*.bin bin/*.hex bin/*.map bin/*.a

.PHONY: all clean

.SILENT:
MAKEFLAGS += --no-print-directory
