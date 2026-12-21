#include "compass.h"
#include "devices.h"
#include "uart.h"
#include <stdio.h>
#include <string.h>

// Каждый коэффициент занимает один байт. Все три читаем одной операцией.
static volatile uint32_t scales = 100U | (100U << 8) | (100U << 16);

// При горизонтальном повороте точки (X, Y) описывают окружность.
// Вычитаем координаты её центра, измеренные на этом стенде.
static void correct_magnetic_offset(int field[AXIS_COUNT]) {
    const int offset_x = 571;
    const int offset_y = 2519;
    field[X] -= offset_x;
    field[Y] -= offset_y;
}

static void align_to_screen(int field[AXIS_COUNT]) {
    // Ось X датчика направлена влево относительно экрана.
    const int x = -field[X];
    const int y = field[Y];

    // Когда плата смотрела на север по телефону, стрелка отклонялась
    // вправо на 45,28°. Поворачиваем вектор влево на тот же угол.
    // Синус и косинус умножены на 10000 для целочисленного расчёта.
    const int cosine = 7036;
    const int sine = 7106;
    field[X] = (x * cosine - y * sine) / 10000;
    field[Y] = (x * sine + y * cosine) / 10000;
}

static void apply_scale(int field[AXIS_COUNT]) {
    uint32_t settings = scales;
    for (int axis = X; axis < AXIS_COUNT; axis++) {
        int percent = (settings >> (8 * axis)) & 255;
        field[axis] = field[axis] * percent / 100;
    }
}

static bool refresh_screen(Message *message) {
    static unsigned frame;
    int field[AXIS_COUNT];
    if (!read_magnetic_field(field))
        return false;
    correct_magnetic_offset(field);
    align_to_screen(field);
    apply_scale(field);
    if (!show_compass(field, frame))
        return false;
    snprintf(message->text, sizeof message->text, "DATA %d %d %d %u\n", field[X], field[Y],
             field[Z], frame);
    frame = (frame + 1) % 100;
    return true;
}

bool update_compass(Message *message) {
    static bool ready;
    if (!ready)
        ready = devices_init();
    if (ready && refresh_screen(message))
        return true;
    // После сбоя заново настроим оба устройства на общей шине.
    ready = false;
    strcpy(message->text, "I2C_ERROR\n");
    return false;
}

void send_to_pc(const char *s) {
    while (*s)
        if (uart_putc(*s))
            s++;
        else
            pause_ms(1);
}

static void handle_command(char *s) {
    if (!strcmp(s, "PING")) {
        send_to_pc("PONG\n");
        return;
    }
    if (strncmp(s, "SET ", 4))
        goto error;
    uint32_t packed = 0;
    for (unsigned i = 0; i < 3; i++) {
        s += i ? 1 : 4;
        if (*s < '0' || *s > '9')
            goto error;
        unsigned n = 0;
        while (*s >= '0' && *s <= '9') {
            n = n * 10 + (*s++ - '0');
            if (n > 200)
                goto error;
        }
        if (*s != (i == 2 ? 0 : ' '))
            goto error;
        packed |= n << (8 * i);
    }
    scales = packed;
    send_to_pc("OK\n");
    return;
error:
    send_to_pc("ERR\n");
}

void process_pc_commands(void) {
    static char buf[32];
    static unsigned used;
    char c;
    for (int i = 0; i < 128 && uart_getc(&c); i++) {
        if (c == '\n') {
            if (used < sizeof buf) {
                buf[used] = 0;
                handle_command(buf);
            } else
                send_to_pc("ERR\n");
            used = 0;
        } else if (c != '\r' && used < sizeof buf)
            buf[used++] = c;
    }
}
