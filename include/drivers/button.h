/**
 * @file button.h
 * @brief Button input driver with debouncing
 * 
 * Handles button state reading with software debouncing.
 */

#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>
#include <stdbool.h>

// Button identifiers
typedef enum {
    BUTTON_NEXT,      // PWM3 (PE5) - Navigate forward
    BUTTON_PREV,      // PWM2 (PE4) - Navigate backward
    BUTTON_OK         // RXD1 (PD2) - Confirm/Action
} button_id_t;

// Button states
typedef enum {
    BUTTON_STATE_RELEASED = 0,
    BUTTON_STATE_PRESSED = 1
} button_state_t;

/**
 * @brief Initialize button GPIO pins
 * 
 * Configures pins as inputs with pull-ups enabled.
 */
void button_init(void);

/**
 * @brief Read current button state (debounced)
 * 
 * @param button Button to read
 * @return true if button is pressed, false if released
 */
bool button_is_pressed(button_id_t button);

/**
 * @brief Check if button was just pressed (edge detection)
 * 
 * Returns true only once per button press, must be called regularly.
 * 
 * @param button Button to check
 * @return true if button was just pressed, false otherwise
 */
bool button_was_pressed(button_id_t button);

/**
 * @brief Check if button has been held down for a long time
 * 
 * @param button Button to check
 * @param duration_ms Minimum hold duration in milliseconds
 * @return true if button held for specified duration, false otherwise
 */
bool button_is_held(button_id_t button, uint16_t duration_ms);

/**
 * @brief Update button states (call this regularly in main loop)
 * 
 * Updates internal debounce logic and edge detection.
 */
void button_update(void);

#endif // BUTTON_H
