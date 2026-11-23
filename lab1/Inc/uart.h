#ifndef UART_H
#define UART_H

#include <stdbool.h>
#include <stdint.h>

void uart_init(uint32_t peripheral_clock_hz);
void uart_set_interrupts(bool enabled);
bool uart_getc(char *out);
// Returns false if the interrupt transmit queue is full.
bool uart_putc(char byte);

#endif
