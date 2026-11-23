#ifndef I2C_REGISTER_H
#define I2C_REGISTER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { I2C_PENDING, I2C_DONE, I2C_FAILED } I2cResult;

void i2c_init(void);
void i2c_start(uint32_t now, uint8_t address, uint8_t reg, bool read, uint8_t value);
I2cResult i2c_poll(uint32_t now, uint8_t *value);

#endif
