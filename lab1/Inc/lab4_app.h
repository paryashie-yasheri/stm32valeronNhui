#ifndef LAB4_APP_H
#define LAB4_APP_H

#include "garland.h"

void lab4_app_init(uint32_t now);
/* Codes 1–12 are the matrix keys. Code 0 is the side button. */
unsigned lab4_app_press(unsigned code, char reply[GARLAND_REPLY_SIZE]);

#endif
