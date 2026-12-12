#!/bin/bash

openocd -f interface/stlink.cfg -f target/stm32h7x.cfg \
  -c "adapter speed 240" \
  -c "reset_config none" \
  -c "program bin/firmware.elf verify reset exit"
