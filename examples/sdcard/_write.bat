@echo off

STM32_Programmer_CLI.exe -c port=SWD -w bin\firmware.hex -rst -run
