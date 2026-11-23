#ifndef KEYPAD_H
#define KEYPAD_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t since;
    uint16_t candidate;
    bool locked;
} KeyDebounce;

/* Accepts a whole matrix scan. Returns a 1-based press code or zero. */
unsigned key_press(KeyDebounce *keys, uint16_t mask, uint32_t now);
void keypad_init(void);
unsigned keypad_poll(uint32_t now);

#endif
