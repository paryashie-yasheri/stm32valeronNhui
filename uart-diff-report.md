# Отчёт об изменениях UART

В `lab1/Src/uart.c` добавлено 15 строк и удалено 5 относительно `HEAD`. Изменения относятся к обработчику прерываний USART6 в ветке прямого доступа к регистрам.

## Что изменилось

- Маска `1U << 3` получила имя `RX_OVERRUN`. Обработчик использует её при проверке флага `SR.ORE`.
- Комментарии поясняют флаги готовности приёма и передачи, биты разрешения прерываний и расчёт позиции в NVIC. Для IRQ 71 это регистр с индексом 2, смещение 8 байт и бит 7.
- В строке включения прерывания передачи после `else` пробелы заменены двумя табуляциями. Отступ выбивается из оформления соседних строк.

## Влияние на работу

Поведение обработчика совпадает с версией в `HEAD`. Если установлен `RXNE` или `ORE`, обработчик после чтения `SR` читает `DR`. Эта последовательность сбрасывает `ORE`. Байт попадает в очередь только при установленном `RXNE`. Если очередь заполнена, обработчик увеличивает `rx_dropped`.

`git diff --check` прошёл. Сборка и проверка на плате не выполнялись.

## Полный код lab1/Src/uart.c

```c
#include "board.h"
#include "uart.h"

#include <stdatomic.h>

#ifdef LAB2_USE_HAL
#include "stm32f4xx_hal.h"
#endif

#ifndef UART_QUEUE_CAPACITY
#define UART_QUEUE_CAPACITY 128
#endif

// The producer advances head and the consumer advances tail.
// Keep one extra slot to distinguish full from empty.
typedef struct {
    char bytes[UART_QUEUE_CAPACITY + 1];
    atomic_uint head;
    atomic_uint tail;
} Queue;

static Queue rx, tx;
static bool interrupt_mode;
static volatile uint32_t rx_dropped;

static bool push(Queue *queue, char byte)
{
    unsigned head = queue->head;
    unsigned next = (head + 1) % sizeof(queue->bytes);
    if (next == queue->tail)
        return false;

    queue->bytes[head] = byte;
    queue->head = next;
    return true;
}

static bool pop(Queue *queue, char *byte)
{
    unsigned tail = queue->tail;
    if (tail == queue->head)
        return false;

    *byte = queue->bytes[tail];
    queue->tail = (tail + 1) % sizeof(queue->bytes);
    return true;
}

static bool tx_empty(void)
{
    return tx.head == tx.tail;
}

#ifdef LAB2_USE_HAL
static UART_HandleTypeDef uart;
static uint8_t incoming, outgoing;

static void request_transmit(void)
{
    NVIC_SetPendingIRQ(USART6_IRQn);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *handle)
{
    if (handle == &uart) {
        if (!push(&rx, (char)incoming))
            ++rx_dropped;
        HAL_UART_Receive_IT(&uart, &incoming, 1);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *handle)
{
    if (handle == &uart && uart.RxState == HAL_UART_STATE_READY)
        HAL_UART_Receive_IT(&uart, &incoming, 1);
}

void USART6_IRQHandler(void)
{
    HAL_UART_IRQHandler(&uart);

    char byte;
    if (uart.gState == HAL_UART_STATE_READY && pop(&tx, &byte)) {
        outgoing = (uint8_t)byte;
        HAL_UART_Transmit_IT(&uart, &outgoing, 1);
    }
}

#else

enum {
    RX_READY = 1U << 5,   // SR.RXNE: a received byte is ready to read from DR.
    TX_READY = 1U << 7,   // SR.TXE: DR can accept the next byte to transmit.
    RX_OVERRUN = 1U << 3, // SR.ORE: a new byte arrived before DR was read.

    RX_IRQ = 1U << 5, // CR1.RXNEIE: enable interrupt requests when RXNE is set.
    TX_IRQ = 1U << 7, // CR1.TXEIE: enable interrupt requests when TXE is set.

    // USART6's external interrupt number in the NVIC.
    USART6_IRQ_NUMBER = 71,
    // Each 32-bit NVIC register covers 32 IRQs, one bit per IRQ.
    NVIC_IRQS_PER_REGISTER = 32,
    // IRQ 71 is in register 2 (71 / 32), at byte offset 2 * 4 = 8.
    USART6_NVIC_REGISTER_OFFSET = (USART6_IRQ_NUMBER / NVIC_IRQS_PER_REGISTER)
        * sizeof(uint32_t),
    // IRQ 71 uses bit 7 (71 % 32) within that register.
    USART6_NVIC_IRQ_MASK = 1U << (USART6_IRQ_NUMBER % NVIC_IRQS_PER_REGISTER)
};

static volatile uint32_t *const USART6_NVIC_SET_ENABLE =
    (volatile uint32_t *)(0xE000E100UL + USART6_NVIC_REGISTER_OFFSET);
static volatile uint32_t *const USART6_NVIC_CLEAR_ENABLE =
    (volatile uint32_t *)(0xE000E180UL + USART6_NVIC_REGISTER_OFFSET);
static volatile uint32_t *const USART6_NVIC_SET_PENDING =
    (volatile uint32_t *)(0xE000E200UL + USART6_NVIC_REGISTER_OFFSET);

static void request_transmit(void)
{
    *USART6_NVIC_SET_PENDING = USART6_NVIC_IRQ_MASK;
}

void USART6_IRQHandler(void)
{
    uint32_t status = *USART6_SR;
    // ORE is set when a new byte arrives before the previous byte is read.
    // Reading SR followed by DR clears ORE.
    if (status & (RX_READY | RX_OVERRUN)) {
        char byte = (char)*USART6_DR;
        if ((status & RX_READY) && !push(&rx, byte))
            ++rx_dropped;
    }

    char byte;
    if ((status & TX_READY) && pop(&tx, &byte))
        *USART6_DR = (uint8_t)byte;

    if (tx_empty())
        *USART6_CR1 &= ~TX_IRQ;
    else
		*USART6_CR1 |= TX_IRQ;
}
#endif

#ifdef LAB2_USE_HAL
static void configure_usart(void)
{
    uart.Instance = USART6;
    uart.Init.BaudRate = 38400;
    uart.Init.WordLength = UART_WORDLENGTH_8B;
    uart.Init.StopBits = UART_STOPBITS_1;
    uart.Init.Parity = UART_PARITY_NONE;
    uart.Init.Mode = UART_MODE_TX_RX;
    uart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    uart.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&uart);
}
#else
static void configure_usart(void)
{
    *USART6_CR1 = 0;
    *USART6_CR2 = 0;
    *USART6_CR3 = 0;
    // The project runs from the reset clock configuration: APB2 is 16 MHz.
    *USART6_BRR = (CORE_CLOCK_HZ + 19200U) / 38400U;
    *USART6_CR1 = (1U << 13) | (1U << 3) | (1U << 2);
}
#endif

#ifdef LAB2_USE_HAL
static void configure_interrupts(bool enabled)
{
    if (enabled) {
        HAL_UART_Receive_IT(&uart, &incoming, 1);
        HAL_NVIC_EnableIRQ(USART6_IRQn);
    } else {
        // Complete pending transmit work before handing the peripheral over.
        while (!tx_empty() || uart.gState != HAL_UART_STATE_READY) {}
        HAL_NVIC_DisableIRQ(USART6_IRQn);
        HAL_UART_AbortReceive(&uart);
    }
}
#else
static void configure_interrupts(bool enabled)
{
    if (enabled) {
        *USART6_CR1 |= RX_IRQ;
        *USART6_NVIC_SET_ENABLE = USART6_NVIC_IRQ_MASK;
    } else {
        // Complete pending transmit work before handing the peripheral over.
        while (!tx_empty() || (*USART6_CR1 & TX_IRQ)) {}
        *USART6_NVIC_CLEAR_ENABLE = USART6_NVIC_IRQ_MASK;
        *USART6_CR1 &= ~RX_IRQ;
    }
}
#endif

#ifdef LAB2_USE_HAL
static bool poll_receive(char *out)
{
    uint8_t byte;
    if (HAL_UART_Receive(&uart, &byte, 1, 0) != HAL_OK)
        return false;
    *out = (char)byte;
    return true;
}
#else
static bool poll_receive(char *out)
{
    if (!(*USART6_SR & RX_READY))
        return false;
    *out = (char)*USART6_DR;
    return true;
}
#endif

#ifdef LAB2_USE_HAL
static bool poll_transmit(char byte)
{
    uint8_t data = (uint8_t)byte;
    return HAL_UART_Transmit(&uart, &data, 1, 10) == HAL_OK;
}
#else
static bool poll_transmit(char byte)
{
    while (!(*USART6_SR & TX_READY)) {}
    *USART6_DR = (uint8_t)byte;
    return true;
}
#endif

void uart_init(void)
{
    const uint32_t gpio_c_clock_enable = 1U << 2;
    const uint32_t usart6_clock_enable = 1U << 5;

    // USART6 TX is PC6, and RX is PC7. Both use AF8.
    const uint32_t tx_af_mask = 0xFU << 24;
    const uint32_t rx_af_mask = 0xFU << 28;
    const uint32_t tx_usart6_af = 8U << 24;
    const uint32_t rx_usart6_af = 8U << 28;

    const uint32_t tx_mode_mask = 3U << 12;
    const uint32_t rx_mode_mask = 3U << 14;
    const uint32_t tx_alternate_mode = 2U << 12;
    const uint32_t rx_alternate_mode = 2U << 14;

    const uint32_t tx_pull_mask = 3U << 12;
    const uint32_t rx_pull_mask = 3U << 14;
    const uint32_t tx_no_pull = 0U << 12;
    const uint32_t rx_pull_up = 1U << 14;

    *RCC_AHB1ENR |= gpio_c_clock_enable;
    *RCC_APB2ENR |= usart6_clock_enable;
    (void)*RCC_APB2ENR;
    *GPIOC_AFRL = (*GPIOC_AFRL & ~(tx_af_mask | rx_af_mask))
        | tx_usart6_af | rx_usart6_af;
    *GPIOC_MODER = (*GPIOC_MODER & ~(tx_mode_mask | rx_mode_mask))
        | tx_alternate_mode | rx_alternate_mode;
    *GPIOC_PUPDR = (*GPIOC_PUPDR & ~(tx_pull_mask | rx_pull_mask))
        | tx_no_pull | rx_pull_up;

    configure_usart();
}

void uart_set_interrupts(bool enabled)
{
    if (enabled == interrupt_mode)
        return;

    configure_interrupts(enabled);
    interrupt_mode = enabled;
}

bool uart_getc(char *out)
{
    bool available = pop(&rx, out);
    if (available || interrupt_mode)
        return available;

    return poll_receive(out);
}

bool uart_putc(char byte)
{
    if (!interrupt_mode)
        return poll_transmit(byte);

    if (!push(&tx, byte))
        return false;
    request_transmit();
    return true;
}
```
