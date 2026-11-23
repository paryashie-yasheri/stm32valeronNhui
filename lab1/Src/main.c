#include "board.h"
#include "garland.h"
#include "lab3_hw.h"
#include "uart.h"

void SystemInit(void)
{
}

volatile uint32_t system_millis;

void SysTick_Handler(void)
{
    ++system_millis;
}

int main(void)
{
    lab3_clock_init();
    lab3_pwm_init();
    *SYST_RVR = LAB3_CORE_HZ / 1000U - 1U;
    *SYST_CVR = 0;
    *SYST_CSR = 7;

    uart_init(LAB3_APB2_HZ);
    uart_set_interrupts(true);
    garland_init(system_millis);

    static char reply[GARLAND_REPLY_SIZE] = "Lab 3 Garland | Mode 1 (preset) | speed 100.0%\r\n";
    unsigned sent = 0;
    unsigned pending = sizeof("Lab 3 Garland | Mode 1 (preset) | speed 100.0%\r\n") - 1;
    uint32_t rendered_at = system_millis - 1U;

    for (;;) {
        uint32_t now = system_millis;
        if (now != rendered_at) {
            uint16_t levels[GARLAND_COLORS];
            garland_update(now, levels);
            lab3_pwm_write(levels);
            rendered_at = now;
        }

        if (sent < pending) {
            if (uart_putc(reply[sent]))
                ++sent;
        } else {
            char key;
            if (uart_getc(&key)) {
                sent = 0;
                pending = garland_key(key, reply);
                /* A mode change can reset the animation within this tick. */
                rendered_at = now - 1U;
            }
        }
    }
}
