#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { FRAME_PERIOD_MS = 40, RETRY_MS = 250, MESSAGE_SIZE = 56 };

typedef struct {
    char text[MESSAGE_SIZE];
} Message;

void board_init(void);
bool update_compass(Message *message);
void process_pc_commands(void);
void send_to_pc(const char *text);
uint32_t milliseconds(void);
