#pragma once
#include <stdbool.h>
#include <stdint.h>

void i2c_init(void);
bool i2c_read_register(uint8_t device, uint8_t reg, uint8_t *value);
bool i2c_write_register(uint8_t device, uint8_t reg, uint8_t value);
bool i2c_write(uint8_t device, uint8_t reg, const uint8_t *data, unsigned count);
