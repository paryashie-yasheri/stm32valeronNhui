#include "i2c_register.h"
#include "keypad.h"

enum {
    ADDRESS = 0x71, INPUT = 0, OUTPUT = 1, POLARITY = 2, CONFIGURATION = 3,
    SCAN_INTERVAL_MS = 5, RETRY_MS = 20, ROWS = 4, COLUMNS = 3
};
static const struct { uint8_t reg, value; } setup[] = {
    {CONFIGURATION, 0xFF}, {OUTPUT, 0}, {POLARITY, 0}
};
static enum { SETUP, WAIT_FRAME, SELECT_ROW, READ_COLUMNS } stage;
static uint32_t next_frame;
static uint16_t frame;
static unsigned row, setup_index;
static bool pending;
static KeyDebounce keys;

void keypad_init(void)
{
    i2c_init();
    stage = SETUP;
    next_frame = 0;
    setup_index = 0;
    pending = false;
    keys = (KeyDebounce){0};
}

unsigned keypad_poll(uint32_t now)
{
    uint8_t value = 0;
    I2cResult result;
    if (pending) {
        result = i2c_poll(now, &value);
        if (result == I2C_PENDING)
            return 0;
        pending = false;
        if (result == I2C_FAILED) {
            stage = SETUP;
            setup_index = 0;
            next_frame = now + RETRY_MS;
            /* Discard partial progress. An I2C fault is not a key release. */
            keys.candidate = UINT16_MAX;
            return 0;
        }
    }

    switch (stage) {
    case SETUP:
        if ((int32_t)(now - next_frame) < 0)
            return 0;
        if (setup_index < sizeof(setup) / sizeof(setup[0])) {
            i2c_start(now, ADDRESS, setup[setup_index].reg, false, setup[setup_index].value);
            ++setup_index;
            break;
        }
        stage = WAIT_FRAME;
        return 0;
    case WAIT_FRAME:
        if ((int32_t)(now - next_frame) < 0)
            return 0;
        frame = 0;
        row = 0;
        next_frame = now + SCAN_INTERVAL_MS;
        i2c_start(now, ADDRESS, CONFIGURATION, false, 0xFE);
        stage = SELECT_ROW;
        break;
    case SELECT_ROW:
        i2c_start(now, ADDRESS, INPUT, true, 0);
        stage = READ_COLUMNS;
        break;
    case READ_COLUMNS:
        frame |= (uint16_t)((((value ^ 0xFFU) >> 4) & 7U) << (row * COLUMNS));
        if (++row == ROWS) {
            stage = WAIT_FRAME;
            return key_press(&keys, frame, now);
        }
        i2c_start(now, ADDRESS, CONFIGURATION, false, (uint8_t)~(1U << row));
        stage = SELECT_ROW;
        break;
    }
    pending = true;
    return 0;
}
