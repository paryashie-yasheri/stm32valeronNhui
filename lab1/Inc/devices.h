#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { X, Y, Z, AXIS_COUNT };

enum { OLED_WIDTH = 128, OLED_HEIGHT = 64, FRAME_BYTES = OLED_WIDTH * OLED_HEIGHT / 8 };

void pause_ms(unsigned ms);
bool devices_init(void);
bool read_magnetic_field(int field[AXIS_COUNT]);
bool show_compass(const int field[AXIS_COUNT], unsigned frame);
bool oled_write_frame(const uint8_t pixels[FRAME_BYTES]);
