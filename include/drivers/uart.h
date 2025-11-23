/**
 * @file uart.h
 * @brief UART driver for serial communication and debugging
 * 
 * Provides functions for UART initialization and data transmission.
 * Used for debug output via serial monitor.
 */

#ifndef UART_H
#define UART_H

#include <stdint.h>

/* ==================== UART Configuration ==================== */
#define UART_BAUD_RATE  9600   ///< Default baud rate (testing with 9600 for reliability)
#define UART_BAUD_115200 115200 ///< High-speed baud rate option

/**
 * @brief Initialize UART with default settings (9600 baud, 8N1)
 */
void uart_init(void);

/**
 * @brief Initialize UART with custom baud rate
 * @param baud_rate Desired baud rate (e.g., 9600, 115200)
 */
void uart_init_baud(uint32_t baud_rate);

/**
 * @brief Transmit single byte via UART
 * @param data Byte to transmit
 */
void uart_send_byte(uint8_t data);

/**
 * @brief Transmit null-terminated string via UART
 * @param str Pointer to string
 */
void uart_send_string(const char* str);

/**
 * @brief Transmit byte as hexadecimal (2 characters)
 * @param val Byte to display in hex format
 */
void uart_send_hex(uint8_t val);

/**
 * @brief Transmit newline characters (CR+LF)
 */
void uart_newline(void);

/**
 * @brief Read a line from UART into buffer (blocks up to timeout_ms)
 * @param buf Destination buffer
 * @param maxlen Maximum number of bytes to read (including terminating '\0')
 * @param timeout_ms Timeout in milliseconds to wait for first character (0 = wait forever)
 * @return number of bytes read (excludes terminating '\0'), -1 on timeout/no data
 */
int uart_readline(char* buf, unsigned int maxlen, unsigned long timeout_ms);

/**
 * @brief Read a single byte from UART with timeout
 * @param timeout_ms Timeout in milliseconds (0 = wait forever)
 * @return received byte as int (0-255), or -1 on timeout
 */
int uart_read_byte(unsigned long timeout_ms);

#endif // UART_H