#include "i2c_register.h"

#include <assert.h>

static uint16_t pressed;
static uint8_t configuration, output, polarity;
static unsigned row_reads;
static bool initialized, read_transaction, fail_next;
static uint8_t transaction_register, transaction_value;

void i2c_init(void)
{
    initialized = false;
    configuration = output = 0xFF;
    polarity = 0;
    row_reads = 0;
    pressed = 0;
    fail_next = false;
}

void fake_keys(uint16_t mask)
{
    pressed = mask;
}

void fake_fail_next(void)
{
    fail_next = true;
}

unsigned fake_row_reads(void)
{
    return row_reads;
}

void i2c_start(uint32_t now, uint8_t address, uint8_t reg, bool read, uint8_t value)
{
    (void)now;
    assert(!initialized && address == 0x71);
    initialized = true;
    transaction_register = reg;
    transaction_value = value;
    read_transaction = read;
}

I2cResult i2c_poll(uint32_t now, uint8_t *value)
{
    (void)now;
    assert(initialized);
    initialized = false;
    if (fail_next) {
        fail_next = false;
        return I2C_FAILED;
    }
    if (read_transaction) {
        assert(transaction_register == 0 && output == 0 && polarity == 0);
        ++row_reads;
        unsigned row;
        /* The driver restarts at row zero after an aborted frame. */
        unsigned selected = (unsigned)(configuration ^ 0xFFU);
        assert(selected != 0 && (selected & (selected - 1)) == 0 && selected <= 8);
        for (row = 0; (1U << row) != selected; ++row) {}
        *value = (uint8_t)(0x70U & ~((pressed >> (row * 3)) << 4));
    } else {
        switch (transaction_register) {
        case 1: output = transaction_value; break;
        case 2: polarity = transaction_value; break;
        case 3: configuration = transaction_value; break;
        default: assert(false);
        }
    }
    return I2C_DONE;
}
