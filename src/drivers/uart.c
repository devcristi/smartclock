/**
 * @file uart.c
 * @brief UART driver implementation for ATmega2560
 * 
 * Implements serial communication for debugging and data output.
 * Uses UART0 (pins PE0/PE1 on ATmega2560).
 */

#include "drivers/uart.h"
#include "config.h"
#include <avr/io.h>
#include <util/delay.h>
#include <stddef.h>

/**
 * @brief Calculate UBRR value from baud rate
 * @param baud_rate Desired baud rate
 * @return UBRR register value
 */
static uint16_t uart_calculate_ubrr(uint32_t baud_rate) {
    return (F_CPU / (16UL * baud_rate)) - 1;
}

void uart_init(void) {
    uart_init_baud(UART_BAUD_RATE);
}

void uart_init_baud(uint32_t baud_rate) {
    uint16_t ubrr_value = uart_calculate_ubrr(baud_rate);
    
    // Set baud rate (UBRR0H:UBRR0L)
    UBRR0H = (uint8_t)(ubrr_value >> 8);
    UBRR0L = (uint8_t)ubrr_value;
    
    // Enable transmitter
    UCSR0B = (1 << TXEN0);
    
    // Set frame format: 8 data bits, 1 stop bit, no parity
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

void uart_send_byte(uint8_t data) {
    // Wait for empty transmit buffer
    while (!(UCSR0A & (1 << UDRE0)));
    
    // Put data into buffer, sends the data
    UDR0 = data;
}

void uart_send_string(const char* str) {
    while (*str) {
        uart_send_byte(*str++);
    }
}

void uart_send_hex(uint8_t val) {
    const char hex_chars[] = "0123456789ABCDEF";
    
    // Send high nibble
    uart_send_byte(hex_chars[val >> 4]);
    
    // Send low nibble
    uart_send_byte(hex_chars[val & 0x0F]);
}

void uart_newline(void) {
    uart_send_byte('\r');
    uart_send_byte('\n');
}

int uart_read_byte(unsigned long timeout_ms) {
    // Wait for a received character. If timeout_ms == 0, wait forever.
    if (timeout_ms == 0) {
        while (!(UCSR0A & (1 << RXC0)));
        return UDR0;
    }

    unsigned long waited = 0;
    while (waited < timeout_ms) {
        if (UCSR0A & (1 << RXC0)) {
            return UDR0;
        }
        _delay_ms(1);
        waited++;
    }
    return -1; // timeout
}

int uart_readline(char* buf, unsigned int maxlen, unsigned long timeout_ms) {
    if (buf == NULL || maxlen == 0) return -1;

    // Wait for first character with total timeout
    int c = uart_read_byte(timeout_ms);
    if (c < 0) return -1;

    unsigned int idx = 0;
    // Read until newline or buffer full
    while (c >= 0 && c != '\n' && idx + 1 < maxlen) {
        if (c != '\r') {
            buf[idx++] = (char)c;
        }
        // Wait up to 1s for next char (per-character timeout)
        c = uart_read_byte(1000);
        if (c < 0) break;
    }

    buf[idx] = '\0';
    return idx;
}