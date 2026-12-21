#include "compass.h"

int main(void) {
    board_init();
    for (;;) {
        uint32_t started = milliseconds();
        Message message;
        bool success = update_compass(&message);
        send_to_pc(message.text);

        // Пока не пора рисовать следующий кадр, принимаем команды компьютера.
        unsigned interval = success ? FRAME_PERIOD_MS : RETRY_MS;
        do {
            process_pc_commands();
        } while (milliseconds() - started < interval);
    }
}
