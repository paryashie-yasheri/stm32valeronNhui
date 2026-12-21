CROSS_COMPILE ?= arm-none-eabi-
CC := $(CROSS_COMPILE)gcc
SOURCES := $(wildcard Src/*.c) Startup/startup_stm32f427vitx.s
HEADERS := $(wildcard Inc/*.h)
LINKER_SCRIPT := STM32F427VITX_FLASH.ld
TARGET := build/lab3.elf

$(TARGET): $(SOURCES) $(HEADERS) $(LINKER_SCRIPT)
	mkdir -p $(@D)
	$(CC) -mcpu=cortex-m4 -mthumb -std=c11 -Os -g -Wall -Wextra \
		-Werror -Wno-unused-parameter -ffunction-sections -fdata-sections \
		-IInc --specs=nano.specs --specs=nosys.specs \
		-Wl,--gc-sections -T$(LINKER_SCRIPT) $(SOURCES) -o $@
