/**
 * @file lcd_i2c.c
 * @brief I2C LCD driver implementation for HD44780 + PCF8574
 * 
 * Implements 4-bit mode communication with HD44780-compatible LCD
 * via PCF8574 I2C expander.
 */

#include "drivers/lcd_i2c.h"
#include "drivers/i2c.h"
#include <util/delay.h>

/* PCF8574 pin mapping to LCD (common adapter layout):
 * P0 -> RS (Register Select)
 * P1 -> RW (Read/Write, usually tied to GND)
 * P2 -> E  (Enable)
 * P3 -> Backlight control
 * P4 -> D4
 * P5 -> D5
 * P6 -> D6
 * P7 -> D7
 */

#define LCD_PIN_RS      0x01
#define LCD_PIN_RW      0x02
#define LCD_PIN_E       0x04
#define LCD_PIN_BL      0x08

static uint8_t backlight_state = LCD_PIN_BL;

/**
 * @brief Send byte directly to PCF8574 (no register addressing)
 * 
 * PCF8574 I/O expander doesn't use register addresses.
 * Each I2C write directly sets the 8 output pins.
 */
static void lcd_send_byte(uint8_t data) {
    i2c_send_byte_raw(LCD_I2C_ADDR, data | backlight_state);
}

/**
 * @brief Pulse Enable pin
 */
static void lcd_pulse_enable(uint8_t data) {
    lcd_send_byte(data | LCD_PIN_E);
    _delay_us(1);
    lcd_send_byte(data & ~LCD_PIN_E);
    _delay_us(50);
}

/**
 * @brief Send 4 bits to LCD
 */
static void lcd_write_nibble(uint8_t nibble, uint8_t mode) {
    uint8_t data = (nibble & 0xF0) | mode;
    lcd_pulse_enable(data);
}

/**
 * @brief Send byte to LCD in 4-bit mode
 * 
 * @param value Byte to send
 * @param mode LCD_PIN_RS for data, 0 for command
 */
static void lcd_write_byte(uint8_t value, uint8_t mode) {
    lcd_write_nibble(value & 0xF0, mode);
    lcd_write_nibble((value << 4) & 0xF0, mode);
}

/**
 * @brief Send command to LCD
 */
static void lcd_command(uint8_t cmd) {
    lcd_write_byte(cmd, 0);
    if (cmd == LCD_CMD_CLEAR || cmd == LCD_CMD_HOME) {
        _delay_ms(2);  // Clear/home commands need more time
    } else {
        _delay_us(50);
    }
}

/**
 * @brief Send data to LCD
 */
static void lcd_data(uint8_t data) {
    lcd_write_byte(data, LCD_PIN_RS);
}

int8_t lcd_init(void) {
    // Wait for LCD to power up
    _delay_ms(50);
    
    // Initialize in 4-bit mode (HD44780 initialization sequence)
    lcd_write_nibble(0x30, 0);
    _delay_ms(5);
    lcd_write_nibble(0x30, 0);
    _delay_us(150);
    lcd_write_nibble(0x30, 0);
    _delay_us(150);
    
    // Set to 4-bit mode
    lcd_write_nibble(0x20, 0);
    _delay_us(150);
    
    // Function set: 4-bit, 2 lines, 5x8 font
    lcd_command(LCD_CMD_FUNCTION_SET | 0x08);
    
    // Display control: display on, cursor off, blink off
    lcd_command(LCD_CMD_DISPLAY_CTRL | LCD_FLAG_DISPLAY_ON);
    
    // Clear display
    lcd_clear();
    
    // Entry mode: increment cursor, no shift
    lcd_command(LCD_CMD_ENTRY_MODE | 0x02);
    
    return 0;
}

void lcd_clear(void) {
    lcd_command(LCD_CMD_CLEAR);
    _delay_ms(2);
}

void lcd_home(void) {
    lcd_command(LCD_CMD_HOME);
    _delay_ms(2);
}

void lcd_set_cursor(uint8_t col, uint8_t row) {
    static const uint8_t row_offsets[] = { 0x00, 0x40, 0x14, 0x54 };
    
    if (row >= LCD_ROWS) {
        row = LCD_ROWS - 1;
    }
    
    lcd_command(LCD_CMD_SET_DDRAM_ADDR | (col + row_offsets[row]));
}

void lcd_print(const char* str) {
    while (*str) {
        lcd_data(*str++);
    }
}

void lcd_putc(char c) {
    lcd_data(c);
}

void lcd_backlight(uint8_t on) {
    backlight_state = on ? LCD_PIN_BL : 0;
    lcd_send_byte(0);
}

void lcd_display(uint8_t on) {
    if (on) {
        lcd_command(LCD_CMD_DISPLAY_CTRL | LCD_FLAG_DISPLAY_ON);
    } else {
        lcd_command(LCD_CMD_DISPLAY_CTRL);
    }
}
