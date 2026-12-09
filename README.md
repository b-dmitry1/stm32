# STM32 small library and examples
* Small library for STM32F103, STM32F105(107), STM32F401, STM32F405(407), STM32F429(439), STM32H743, STM32H750, STM32H7B0.
* Usage examples.
* Bootloader.

# !!! UNDER CONSTRUCTION !!!

Status:

| Demo       | f103 | f105 | f401cc | f407 | f429 | h7b0 |
| ---------- | ---- | ---- | ------ | ---- | ---- | ---- |
| Bootloader |      | ok   |        | ok   | ok   | n/a  |
| Blinky     | ok   | ok   | ok     | ok   | ok   | ok   |
| UART       | ok   | ok   | ok     | ok   | ok   | ok   |
| Timer      | ok   | ok   | ok     | ok   | ok   | ok   |
| fm25 (SPI) |      | ok   |        | ok   | ok   |      |
| SoftUSB    |      |      | ok     | ok   | ok   | n/a  |
| VGA (LTDC) | n/a  | n/a  | n/a    | n/a  | ok   | ok   |
| FreeRTOS   | n/a  | n/a  | ok     | ok   | ok   | ok   |

Bootloader PC app: in progress.

## Setting up the environment

At the request of library users, the build process now takes place only within Docker container.
This ensures reproducible builds and eliminates the need to track down the appropriate compiler in Windows.

### Debian-like systems

    sudo apt install docker.io openocd
    
### Windows

Please use Docker Desktop for Windows: https://www.docker.com/products/docker-desktop/

If you wish to use "STM32CubeProgrammer" to write your programs to a microcontroller's flash memory - download and install
"STM32CubeProgrammer" from official STMicroelectronics site: https://www.st.com/en/development-tools/stm32cubeprog.html

**-or-**

If you wish to use "openocd" debugger - it is here: https://openocd.org/pages/getting-openocd.html

## Compiling

On Linux, cd to a project's directory (where "Makefile" located) and type

    ../../build.sh MCU=f103

On Linux, cd to a project's directory (where "Makefile" located) and type

    ../../build.sh MCU=f103

## Flashing

On a Linux hosts:

* openocd 0.11 is required to flash stm32h7xx.
* openocd 0.10 is ok for the others.
* Select your MCU model in a "_write.sh" file and execute it.

On a Windows hosts:

* STM32_Programmer_CLI is a fast and simple way to flash stm32 chips.
* "_write.bat" file may be used to flash firmware.
