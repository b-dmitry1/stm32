@echo off

if "%1"=="" echo Please do not use this script directly & goto :end

rem Set device family here
set "cpufamily=stm32h7xx"

rem Set device linker script here
set "ld=..\..\lib%cpufamily%\stm32h7b0.ld"

rem Set device type here
set "defines=-DSTM32H7B0xx -DSTM32H7XX -DCPU_FREQ=280000000"
set "cpuconfig=-mthumb -mcpu=cortex-m7 -mfloat-abi=hard -mfpu=fpv4-sp-d16"


rem -fno-rtti -fno-use-cxa-atexit
set "cflags=-fmax-errors=3 -x none -fsigned-char -O2 -ffunction-sections -fdata-sections -fno-exceptions -mlittle-endian -g -lm -nostartfiles -Wall"

rem FreeRTOS port.c and portmacro.h path
set "freertos_port=..\..\FreeRTOS\portable\GCC\ARM_CM7F"

call do_compile.bat %1

:end
