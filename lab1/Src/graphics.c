#include "devices.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t pixels[FRAME_BYTES];

// Один байт кодирует восемь пикселей по вертикали.
static void point(int x, int y) {
    if ((unsigned)x < OLED_WIDTH && (unsigned)y < OLED_HEIGHT)
        pixels[x + OLED_WIDTH * (y / 8)] |= 1 << (y % 8);
}

static void line(int x, int y, int dx, int dy) {
    int n = abs(dx) + abs(dy);
    if (!n) {
        point(x, y);
        return;
    }
    for (int i = 0; i <= n; i++)
        point(x + i * dx / n, y + i * dy / n);
}

static void draw_values(const int field[], unsigned frame) {
    static const uint8_t font[][5] = {
        {62, 81, 73, 69, 62},  {0, 66, 127, 64, 0},  {66, 97, 81, 73, 70}, {33, 65, 69, 75, 49},
        {24, 20, 18, 127, 16}, {39, 69, 69, 69, 57}, {60, 74, 73, 73, 48}, {1, 113, 9, 5, 3},
        {54, 73, 73, 73, 54},  {6, 73, 73, 41, 30},  {99, 20, 8, 20, 99},  {3, 4, 120, 4, 3},
        {97, 81, 73, 69, 67},  {8, 8, 8, 8, 8}};
    memset(pixels, 0, sizeof pixels);
    for (int i = 0; i < 4; i++) {
        char s[12];
        if (i < 3)
            snprintf(s, sizeof s, "%c %d", 'X' + i, field[i]);
        else
            snprintf(s, sizeof s, "%02u", frame);
        for (int j = 0; s[j]; j++) {
            char c = s[j];
            if (c == ' ')
                continue;
            int k = c == '-' ? 13 : c >= 'X' ? 10 + c - 'X' : c - '0';
            memcpy(pixels + 256 * i + 6 * j, font[k], 5);
        }
    }
}

static void draw_arrow(int x, int y) {
    // На дисплее номера строк растут вниз, а ось Y компаса направлена вверх.
    y = -y;
    int r = abs(x) > abs(y) ? abs(x) : abs(y);
    if (!r) {
        point(94, 32);
        return;
    }
    x = x * 26 / r;
    y = y * 26 / r;
    line(94, 32, x, y);
    for (int sign = -1; sign <= 1; sign += 2)
        line(94 + x, 32 + y, -x / 3 + sign * y / 5, -y / 3 - sign * x / 5);
}

bool show_compass(const int field[AXIS_COUNT], unsigned frame) {
    draw_values(field, frame);
    draw_arrow(field[X], field[Y]);
    return oled_write_frame(pixels);
}
