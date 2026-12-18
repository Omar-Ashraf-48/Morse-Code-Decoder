#!/bin/bash
arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -ffreestanding -nostdlib -T linker.ld startup.s  src/*.c -Iinclude -o firmware.elf -O0 -g
