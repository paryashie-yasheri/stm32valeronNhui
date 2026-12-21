#include "FreeRTOS.h"
#include "compass.h"
#include "queue.h"
#include "task.h"

static QueueHandle_t latest_message;

// Только эта задача обращается к датчику и экрану. Они делят одну шину I2C.
static void compass_task(void *arg) {
    for (;;) {
        TickType_t started = xTaskGetTickCount();
        Message message = {0};
        bool success = update_compass(&message);
        xQueueOverwrite(latest_message, &message);

        // Отсчитываем период от начала кадра, чтобы учесть время передачи на OLED.
        if (success)
            xTaskDelayUntil(&started, pdMS_TO_TICKS(FRAME_PERIOD_MS));
        else
            vTaskDelay(pdMS_TO_TICKS(RETRY_MS));
    }
}

static void uart_task(void *arg) {
    for (;;) {
        Message message;
        if (xQueueReceive(latest_message, &message, 0) == pdTRUE)
            send_to_pc(message.text);
        process_pc_commands();
        vTaskDelay(pdMS_TO_TICKS(2));
    }
}

int main(void) {
    board_init();
    // Компьютеру достаточно последнего кадра. Очередь хранит одну копию сообщения.
    latest_message = xQueueCreate(1, sizeof(Message));
    configASSERT(latest_message);
    BaseType_t screen = xTaskCreate(compass_task, "OLED", 1024, NULL, 2, NULL);
    BaseType_t serial = xTaskCreate(uart_task, "UART", 512, NULL, 1, NULL);
    configASSERT(screen == pdPASS && serial == pdPASS);
    vTaskStartScheduler();
    for (;;) {
    }
}
