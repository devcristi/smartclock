/**
 * @file menu.h
 * @brief Menu system for navigating between screens
 */

#ifndef MENU_H
#define MENU_H

#include <stdint.h>

// Screen identifiers
typedef enum {
    SCREEN_DATETIME = 0,   // Time and Date display
    SCREEN_STOPWATCH,      // Stopwatch
    SCREEN_ALARM,          // Alarm settings
    SCREEN_MOTION,         // Accelerometer/Gyroscope
    // SCREEN_BME280,         // BME280 sensor (temp/humidity/pressure)
    SCREEN_COUNT           // Total number of screens
} screen_id_t;

/**
 * @brief Initialize menu system
 */
void menu_init(void);

/**
 * @brief Navigate to next screen
 */
void menu_next(void);

/**
 * @brief Navigate to previous screen
 */
void menu_prev(void);

/**
 * @brief Get current active screen
 * 
 * @return Current screen ID
 */
screen_id_t menu_get_current_screen(void);

/**
 * @brief Handle OK button press on current screen
 */
void menu_handle_ok(void);

/**
 * @brief Handle OK button long press on current screen
 */
void menu_handle_ok_long_press(void);

/**
 * @brief Update current screen display
 * 
 * Call this regularly to refresh the display.
 */
void menu_update_display(void);

#endif // MENU_H
