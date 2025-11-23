/**
 * @file system_init.h
 * @brief System initialization and startup routines
 * 
 * High-level initialization functions for the smartwatch system.
 * Handles peripheral setup, device detection, and system diagnostics.
 */

#ifndef SYSTEM_INIT_H
#define SYSTEM_INIT_H

#include <stdint.h>

/**
 * @brief Initialize all system peripherals
 * 
 * Sets up UART, I2C, timers, and other core peripherals.
 * Must be called before any other system functions.
 */
void system_init_peripherals(void);

/**
 * @brief Initialize LCD display
 * 
 * Configures LCD I2C and displays welcome message.
 */
void system_init_display(void);

/**
 * @brief Initialize RTC (Real-Time Clock)
 * 
 * Configures DS3231 RTC for time tracking.
 */
void system_init_rtc(void);

/**
 * @brief Apply one-time RTC time correction
 * 
 * Subtracts 1 second from current RTC time, but only on first run.
 * Uses EEPROM to track if correction was already applied.
 * Safe to call on every boot - will skip if already corrected.
 */
void system_apply_rtc_correction_once(void);

/**
 * @brief Perform I2C device discovery and report results
 * 
 * Scans the I2C bus for connected devices and prints
 * a diagnostic report via UART including known device detection.
 */
void system_scan_and_report_devices(void);

/**
 * @brief Main application loop
 * 
 * Handles periodic tasks, sensor readings, and event processing.
 * This function never returns.
 */
void system_main_loop(void);

#endif // SYSTEM_INIT_H
