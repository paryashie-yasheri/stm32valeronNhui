#include "board.h"
#include "compass.h"
#include "devices.h"
#include "uart.h"

#define REGISTER(address) (*(volatile uint32_t *)(address))
#define RCC_CR REGISTER(0x40023800UL)
#define RCC_PLLCFGR REGISTER(0x40023804UL)
#define RCC_CFGR REGISTER(0x40023808UL)
#define RCC_APB1ENR REGISTER(0x40023840UL)
#define PWR_CR REGISTER(0x40007000UL)
#define FLASH_ACR REGISTER(0x40023C00UL)

static void configure_clock(void) {
    // При 90 МГц чтение Flash требует дополнительных тактов ожидания.
    RCC_APB1ENR |= 1U << 28;
    (void)RCC_APB1ENR;
    PWR_CR |= 3U << 14;
    FLASH_ACR = (3U << 8) | 3U;

    // PLL даёт 16 МГц / 16 * 360 / 4 = 90 МГц. Обе шины APB работают на 45 МГц.
    RCC_PLLCFGR = 16U | (360U << 6) | (1U << 16) | (8U << 24);
    RCC_CFGR = (4U << 10) | (4U << 13);
    RCC_CR |= 1U << 24;
    while ((RCC_CR & (1U << 25)) == 0) {
    }
    RCC_CFGR |= 2U;
    while ((RCC_CFGR & (3U << 2)) != (2U << 2)) {
    }
}

void SystemInit(void) {}

#include "FreeRTOS.h"
#include "task.h"

void pause_ms(unsigned ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

void board_init(void) {
    configure_clock();
    uart_init(45000000U);
    uart_set_interrupts(true);
}
