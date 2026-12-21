CROSS_COMPILE ?= arm-none-eabi-
CC := $(CROSS_COMPILE)gcc
SOURCES := $(wildcard Src/*.c Src/FreeRTOS/*.c) Startup/startup_stm32f427vitx.s
HEADERS := $(wildcard Inc/*.h Inc/FreeRTOS/*.h)
LINKER_SCRIPT := STM32F427VITX_FLASH.ld
TARGET := build/lab4.elf

$(TARGET): $(SOURCES) $(HEADERS) $(LINKER_SCRIPT)
	mkdir -p $(@D)
	$(CC) -mcpu=cortex-m4 -mthumb -std=c11 -Os -g -Wall -Wextra \
		-Werror -Wno-unused-parameter -ffunction-sections -fdata-sections \
		-IInc -IInc/FreeRTOS -mfpu=fpv4-sp-d16 -mfloat-abi=hard --specs=nano.specs --specs=nosys.specs \
		-Wl,--gc-sections -T$(LINKER_SCRIPT) $(SOURCES) -o $@
