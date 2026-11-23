#include "lab4_app.h"

#include <stdbool.h>
#include <stdio.h>

static bool test_mode;

void lab4_app_init(uint32_t now)
{
    test_mode = false;
    garland_init(now);
}

unsigned lab4_app_press(unsigned code, char reply[GARLAND_REPLY_SIZE])
{
    if (code == 0) {
        test_mode = !test_mode;
        return (unsigned)snprintf(reply, GARLAND_REPLY_SIZE, "Lab 4 | %s mode\r\n",
                                  test_mode ? "Keypad test" : "Application");
    }
    if (code > 12)
        return 0;
    if (test_mode)
        return (unsigned)snprintf(reply, GARLAND_REPLY_SIZE, "Key %u\r\n", code);

    static const char actions[] = "12345??????\n";
    static const char editor[] = "gyro+-][fqas";
    bool editing = garland_is_editing();
    unsigned length = garland_key((editing ? editor : actions)[code - 1], reply);
    if (!editing && garland_is_editing()) {
        length += (unsigned)snprintf(reply + length, GARLAND_REPLY_SIZE - length,
            "1/2/3/4=green/yellow/red/off 5/6=brightness +/- 7/8=time +/-\r\n"
            "9=fade 10=cancel 11=add 12=save\r\n");
    }
    return length;
}
