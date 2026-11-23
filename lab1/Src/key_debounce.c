#include "keypad.h"

enum { DEBOUNCE_MS = 25 };

unsigned key_press(KeyDebounce *keys, uint16_t mask, uint32_t now)
{
    bool multiple = (mask & (mask - 1U)) != 0;
    if (multiple)
        keys->locked = true;

    if (mask != keys->candidate) {
        keys->candidate = mask;
        keys->since = now;
        return 0;
    }
    if (now - keys->since < DEBOUNCE_MS)
        return 0;
    if (mask == 0) {
        keys->locked = false;
        return 0;
    }
    if (keys->locked)
        return 0;

    keys->locked = true;
    unsigned code = 1;
    while ((mask >>= 1) != 0)
        ++code;
    return code;
}
