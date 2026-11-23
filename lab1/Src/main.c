#include "board.h"
#include "keypad.h"
#include "lab3_hw.h"
#include "lab4_app.h"
#include "uart.h"

void SystemInit(void)
{
}

volatile uint32_t system_millis;

void SysTick_Handler(void)
{
    ++system_millis;
}

static void side_button_init(void)
{
    *RCC_AHB1ENR |= 1U << 2;
    (void)*RCC_AHB1ENR;
    *GPIOC_MODER &= ~(3U << (BUTTON_PIN * 2U));
    *GPIOC_PUPDR = (*GPIOC_PUPDR & ~(3U << (BUTTON_PIN * 2U))) | (1U << (BUTTON_PIN * 2U));
}

int main(void)
{
    lab3_clock_init();
    lab3_pwm_init();
    side_button_init();
    keypad_init();

    *SYST_RVR = LAB3_CORE_HZ / 1000U - 1U;
    *SYST_CVR = 0;
    *SYST_CSR = 7;

    uart_init(LAB3_APB2_HZ);
    uart_set_interrupts(true);
    lab4_app_init(system_millis);

    static const char startup[] = "Lab 4 Garland | Application mode | Mode 1 (preset)\r\n";
    static char reply[GARLAND_REPLY_SIZE];
    const char *output = startup;
    unsigned sent = 0, length = sizeof(startup) - 1;
    uint32_t rendered_at = system_millis - 1U;
    KeyDebounce side_button = {0};

    enum { EVENT_CAPACITY = 16 };
    uint8_t events[EVENT_CAPACITY];
    unsigned head = 0, tail = 0, count = 0;
    bool input_overflow = false;

    for (;;) {
        uint32_t now = system_millis;
        if (now != rendered_at) {
            uint16_t levels[GARLAND_COLORS];
            garland_update(now, levels);
            lab3_pwm_write(levels);
            rendered_at = now;
        }

        /* Drain unused RX bytes so a connected terminal cannot fill the RX queue. */
        char ignored;
        uart_getc(&ignored);

        unsigned button = key_press(&side_button, (*GPIOC_IDR & (1U << BUTTON_PIN)) == 0, now);
        unsigned key = keypad_poll(now);
        unsigned input[] = {button ? 0 : 13, key ? key : 13};
        for (unsigned i = 0; i < sizeof(input) / sizeof(input[0]); ++i) {
            if (input[i] > 12)
                continue;
            if (count == EVENT_CAPACITY) {
                input_overflow = true;
                continue;
            }
            events[head] = (uint8_t)input[i];
            head = (head + 1) % EVENT_CAPACITY;
            ++count;
        }

        if (sent < length) {
            if (uart_putc(output[sent]))
                ++sent;
        } else if (count) {
            output = reply;
            sent = 0;
            length = lab4_app_press(events[tail], reply);
            tail = (tail + 1) % EVENT_CAPACITY;
            --count;
            rendered_at = now - 1U;
        } else if (input_overflow) {
            static const char overflow[] = "Lab 4 | Input queue full\r\n";
            output = overflow;
            sent = 0;
            length = sizeof(overflow) - 1;
            input_overflow = false;
        }
    }
}
