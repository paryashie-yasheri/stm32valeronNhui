#ifndef GARLAND_H
#define GARLAND_H

#include <stdbool.h>
#include <stdint.h>

enum { GARLAND_FULL = 10000, GARLAND_COLORS = 3, GARLAND_REPLY_SIZE = 512 };

void garland_init(uint32_t now);
bool garland_is_editing(void);
void garland_update(uint32_t now, uint16_t levels[GARLAND_COLORS]);
/* A CRLF pair represents one Enter. Returns 0 for its trailing LF. */
unsigned garland_key(char key, char reply[GARLAND_REPLY_SIZE]);

#endif
