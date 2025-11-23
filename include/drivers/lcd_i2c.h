/**
 * @file lcd_i2c.h
 * @brief I2C LCD driver for HD44780-compatible displays with PCF8574 I2C adapter
 * 
 * Supports 16x2 and 20x4 character LCD displays connected via I2C.
 * Uses PCF8574 I2C expander commonly found on LCD I2C adapters.
 */

#ifndef LCD_I2C_H
#define LCD_I2C_H

#include <stdint.h>

/* ==================== LCD Configuration ==================== */
#define LCD_I2C_ADDR    0x27    ///< I2C address of LCD (common: 0x27 or 0x3F)
#define LCD_COLS        16      ///< Number of columns (16 or 20)
#define LCD_ROWS        2       ///< Number of rows (2 or 4)

/* ==================== LCD Commands ==================== */
#define LCD_CMD_CLEAR           0x01
#define LCD_CMD_HOME            0x02
#define LCD_CMD_ENTRY_MODE      0x04
#define LCD_CMD_DISPLAY_CTRL    0x08
#define LCD_CMD_CURSOR_SHIFT    0x10
#define LCD_CMD_FUNCTION_SET    0x20
#define LCD_CMD_SET_CGRAM_ADDR  0x40
#define LCD_CMD_SET_DDRAM_ADDR  0x80

/* ==================== LCD Flags ==================== */
#define LCD_FLAG_DISPLAY_ON     0x04
#define LCD_FLAG_CURSOR_ON      0x02
#define LCD_FLAG_BLINK_ON       0x01
#define LCD_FLAG_BACKLIGHT_ON   0x08

/**
 * @brief Initialize LCD display
 * 
 * Configures LCD in 4-bit mode via I2C expander.
 * Must be called before any other LCD functions.
 * 
 * @return 0 on success, -1 on I2C communication error
 */
int8_t lcd_init(void);

/**
 * @brief Clear LCD display and return cursor to home
 */
void lcd_clear(void);

/**
 * @brief Return cursor to home position (0,0)
 */
void lcd_home(void);

/**
 * @brief Set cursor position
 * 
 * @param col Column (0 to LCD_COLS-1)
 * @param row Row (0 to LCD_ROWS-1)
 */
void lcd_set_cursor(uint8_t col, uint8_t row);

/**
 * @brief Print null-terminated string to LCD
 * 
 * @param str String to display
 */
void lcd_print(const char* str);

/**
 * @brief Print single character to LCD
 * 
 * @param c Character to display
 */
void lcd_putc(char c);

/**
 * @brief Turn LCD backlight on or off
 * 
 * @param on 1 = backlight on, 0 = backlight off
 */
void lcd_backlight(uint8_t on);

/**
 * @brief Control display visibility
 * 
 * @param on 1 = display on, 0 = display off (content preserved)
 */
void lcd_display(uint8_t on);

#endif // LCD_I2C_H
