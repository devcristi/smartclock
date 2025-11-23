/**
 * @file bme280_menu.h
 * @brief Separate menu screen for BME280 sensor (temperature, humidity, pressure)
 */

#ifndef BME280_MENU_H
#define BME280_MENU_H

#include <stdint.h>

/**
 * @brief Initialize BME280 menu (initializes sensor as needed)
 */
void bme280_menu_init(void);

/**
 * @brief Render/update the BME280 screen on the LCD
 */
void display_bme280_screen(void);

#endif // BME280_MENU_H
