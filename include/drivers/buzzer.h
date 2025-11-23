/**
 * @file buzzer.h
 * @brief Buzzer driver for alarm notifications
 */

#ifndef BUZZER_H
#define BUZZER_H

#include <stdint.h>

/**
 * @brief Initialize buzzer PWM on pin 11 (PB5 - OC1A)
 */
void buzzer_init(void);

/**
 * @brief Turn buzzer on at specified frequency
 * 
 * @param frequency_hz Frequency in Hz (e.g., 2000 for 2kHz)
 */
void buzzer_on(uint16_t frequency_hz);

/**
 * @brief Turn buzzer off
 */
void buzzer_off(void);

/**
 * @brief Beep buzzer for a short duration
 * 
 * @param frequency_hz Frequency in Hz
 * @param duration_ms Duration in milliseconds
 */
void buzzer_beep(uint16_t frequency_hz, uint16_t duration_ms);

#endif // BUZZER_H
