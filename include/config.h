/**
 * @file config.h
 * @brief Hardware configuration and pin definitions for ATmega2560 smartwatch
 * 
 * Defines all hardware connections, I2C addresses, and system parameters.
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <avr/io.h>

/* ==================== System Configuration ==================== */
// F_CPU is defined by Arduino framework (16MHz for Mega2560)
// #define F_CPU 16000000UL  ///< CPU frequency in Hz (16 MHz)

/* ==================== I2C Device Addresses ==================== */
#define MPU6050_ADDR    0x68  ///< MPU6050 accelerometer/gyroscope I2C address
#define DS3231_ADDR     0x68  ///< DS3231 RTC I2C address (same as MPU6050!)
#define BME280_ADDR     0x76  ///< BME280 temperature/humidity sensor I2C address (NU 0x50!)
#define EEPROM_ADDR     0x50  ///< External EEPROM I2C address

/* ==================== Button Pin Definitions ==================== */
#define BUTTON_1_PIN    PD2   ///< Button 1 pin (INT0)
#define BUTTON_2_PIN    PD3   ///< Button 2 pin (INT1)
#define BUTTON_3_PIN    PE4   ///< Button 3 pin

/* ==================== Button Port Definitions ==================== */
#define BUTTON_1_PORT   PORTD ///< Button 1 port
#define BUTTON_2_PORT   PORTD ///< Button 2 port (CORECTAT - era duplicat!)
#define BUTTON_3_PORT   PORTE ///< Button 3 port

/* ==================== Button Data Direction Registers ==================== */
#define BUTTON_1_DDR    DDRD  ///< Button 1 data direction register
#define BUTTON_2_DDR    DDRD  ///< Button 2 data direction register
#define BUTTON_3_DDR    DDRE  ///< Button 3 data direction register

/* ==================== Buzzer Configuration ==================== */
#define BUZZER_PIN      PB5   ///< Buzzer control pin (OC1A - PWM capable)
#define BUZZER_PORT     PORTB ///< Buzzer port
#define BUZZER_DDR      DDRB  ///< Buzzer data direction register

/* ==================== Timing Configuration ==================== */
#define DEBOUNCE_TIME_MS  50  ///< Button debounce time in milliseconds

#endif // CONFIG_H