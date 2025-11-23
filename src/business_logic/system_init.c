/**
 * @file system_init.c
 * @brief System initialization and startup implementation
 * 
 * Implements high-level system initialization and device discovery.
 */

#include "business_logic/system_init.h"
#include "business_logic/menu.h"
#include "config.h"
#include "drivers/i2c.h"
#include "drivers/uart.h"
#include "drivers/lcd_i2c.h"
#include "drivers/ds3231.h"
#include "drivers/button.h"
#include "drivers/timer.h"
#include "drivers/buzzer.h"
#include "drivers/bme280.h"
#include "drivers/mpu6050.h"
#include "utils/i2c_scanner.h"
#include <util/delay.h>
#include <avr/pgmspace.h>
#include <avr/eeprom.h>
#include <string.h>

// EEPROM address for time correction flag
#define EEPROM_TIME_CORRECTED_FLAG  0x00
#define TIME_CORRECTION_MAGIC       0xAB  // Magic number to indicate correction done

// Display timing constants
#define DISPLAY_INIT_DELAY_MS       1000
#define DISPLAY_MESSAGE_DELAY_MS    2000
#define RTC_SETUP_DELAY_MS          100

// LCD display dimensions
#define LCD_LINE_FIRST              0
#define LCD_LINE_SECOND             1
#define LCD_COLUMN_START            0

// Initial time setup (set once on first boot or when needed)
#define INITIAL_TIME_HOURS          9
#define INITIAL_TIME_MINUTES        59
#define INITIAL_TIME_SECONDS        0
#define INITIAL_DATE_DAY            19
#define INITIAL_DATE_MONTH          11
#define INITIAL_DATE_YEAR           25
#define INITIAL_DAY_OF_WEEK         4  // monday

// Display update timing
#define MAIN_LOOP_DELAY_MS          1000

void system_init_peripherals(void) {
    uart_init();
    i2c_init(I2C_SPEED_100KHZ);
    timer_init();  // Initialize timer for interrupts
    button_init();
    buzzer_init(); // Initialize buzzer PWM
    menu_init();
}

void system_init_display(void) {
    lcd_init();
    lcd_clear();
    lcd_set_cursor(LCD_COLUMN_START, LCD_LINE_FIRST);
    lcd_print("Smartwatch v1");
    lcd_set_cursor(LCD_COLUMN_START, LCD_LINE_SECOND);
    lcd_print("devcristi");
    _delay_ms(DISPLAY_MESSAGE_DELAY_MS);  // Show welcome for 2 seconds
    lcd_clear();  // Clear before menu takes over
    
    // Initialize BME280 sensor
    if (bme280_init() == BME280_OK) {
        uart_send_string("[INFO] BME280 initialized successfully\r\n");
    } else {
        uart_send_string("[WARN] BME280 init failed\r\n");
    }
    
    // Initialize MPU6050 sensor (AD0 = HIGH, address 0x69)
    uart_send_string("[INFO] Initializing MPU6050...\r\n");
    if (mpu6050_init() == MPU6050_OK) {
        uart_send_string("[OK] MPU6050 initialized at 0x69\r\n");
    } else {
        uart_send_string("[WARN] MPU6050 init failed\r\n");
    }
}

void system_init_rtc(void) {
    ds3231_init();
    
    // ========================================================================
    // TIME SETUP SECTION - Enable this ONLY when you need to set initial time
    // Change #if 0 to #if 1 to enable, then change back to #if 0
    // ========================================================================
    #if 0
    
    uart_send_string("\r\n[DEBUG] === RTC Test Start ===\r\n");
    
    // Test 1: Read current time
    rtc_time_t current_time;
    ds3231_get_time(&current_time);
    
    uart_send_string("[DEBUG] RTC read: ");
    uart_send_hex(current_time.hours);
    uart_send_string(":");
    uart_send_hex(current_time.minutes);
    uart_send_string(" Date: ");
    uart_send_hex(current_time.date);
    uart_send_string("/");
    uart_send_hex(current_time.month);
    uart_send_string("/");
    uart_send_hex(current_time.year);
    uart_newline();
    
    // Test 2: Write DIRECTLY to seconds register to test write capability
    uart_send_string("[DEBUG] Testing direct write to seconds register...\r\n");
    const uint8_t TEST_SECONDS_BCD = 0x30;  // 30 seconds in BCD
    const uint8_t DS3231_SECONDS_REG = 0x00;
    
    uint8_t write_result = i2c_write_byte(DS3231_ADDR, DS3231_SECONDS_REG, TEST_SECONDS_BCD);
    uart_send_string("[DEBUG] Write seconds result: ");
    uart_send_hex(write_result);
    uart_newline();
    
    _delay_ms(RTC_SETUP_DELAY_MS);
    
    // Test 3: Read back seconds
    uint8_t read_seconds = 0;
    uint8_t read_result = i2c_read_byte(DS3231_ADDR, DS3231_SECONDS_REG, &read_seconds);
    uart_send_string("[DEBUG] Read seconds result: ");
    uart_send_hex(read_result);
    uart_send_string(" Value: ");
    uart_send_hex(read_seconds);
    uart_newline();
    
    // Now try full time set
    rtc_time_t new_time = {0};
    
    new_time.hours = INITIAL_TIME_HOURS;
    new_time.minutes = INITIAL_TIME_MINUTES;
    new_time.seconds = INITIAL_TIME_SECONDS;
    new_time.date = INITIAL_DATE_DAY;
    new_time.month = INITIAL_DATE_MONTH;
    new_time.year = INITIAL_DATE_YEAR;
    new_time.day = INITIAL_DAY_OF_WEEK;
    
    uart_send_string("[DEBUG] Setting full time to: ");
    uart_send_hex(new_time.hours);
    uart_send_string(":");
    uart_send_hex(new_time.minutes);
    uart_newline();
    
    int8_t result = ds3231_set_time(&new_time);
    
    uart_send_string("[DEBUG] Set time result: ");
    uart_send_hex(result);
    uart_newline();
    
    _delay_ms(RTC_SETUP_DELAY_MS);
    
    // Read back immediately
    ds3231_get_time(&current_time);
    uart_send_string("[DEBUG] RTC after write: ");
    uart_send_hex(current_time.hours);
    uart_send_string(":");
    uart_send_hex(current_time.minutes);
    uart_send_string(" Date: ");
    uart_send_hex(current_time.date);
    uart_send_string("/");
    uart_send_hex(current_time.month);
    uart_send_string("/");
    uart_send_hex(current_time.year);
    uart_newline();
    
    lcd_clear();
    lcd_set_cursor(LCD_COLUMN_START, LCD_LINE_FIRST);
    lcd_print("RTC Test!");
    lcd_set_cursor(LCD_COLUMN_START, LCD_LINE_SECOND);
    lcd_print("Check Serial");
    _delay_ms(DISPLAY_MESSAGE_DELAY_MS);
    
    uart_send_string("[DEBUG] === RTC Test End ===\r\n\r\n");
    #endif  // End of time setup section
    _delay_ms(RTC_SETUP_DELAY_MS);
}

/**
 * @brief Apply one-time RTC correction (subtract 1 second)
 * 
 * This function checks EEPROM to see if time correction was already applied.
 * If not, it reads current RTC time, subtracts 1 second, writes it back,
 * and marks the correction as done in EEPROM.
 */
void system_apply_rtc_correction_once(void) {
    // Check if correction was already applied
    uint8_t correction_flag = eeprom_read_byte((uint8_t*)EEPROM_TIME_CORRECTED_FLAG);
    
    if (correction_flag == TIME_CORRECTION_MAGIC) {
        // Correction already applied, skip
        uart_send_string("[INFO] Time correction already applied, skipping\r\n");
        return;
    }
    
    uart_send_string("[INFO] Applying one-time time correction (-1 second)...\r\n");
    
    // Read current time
    rtc_time_t current_time;
    if (ds3231_get_time(&current_time) != 0) {
        uart_send_string("[ERROR] Failed to read RTC for correction\r\n");
        return;
    }
    
    // Subtract 1 second
    if (current_time.seconds > 0) {
        current_time.seconds--;
    } else {
        // Handle underflow: 00 seconds becomes 59 seconds, decrement minute
        current_time.seconds = 59;
        
        if (current_time.minutes > 0) {
            current_time.minutes--;
        } else {
            // Handle minute underflow: 00:00 becomes 23:59 (previous day)
            current_time.minutes = 59;
            
            if (current_time.hours > 0) {
                current_time.hours--;
            } else {
                current_time.hours = 23;
                // Note: Not handling date rollback for simplicity
            }
        }
    }
    
    // Write corrected time back to RTC
    if (ds3231_set_time(&current_time) != 0) {
        uart_send_string("[ERROR] Failed to write corrected time\r\n");
        return;
    }
    
    // Mark correction as done in EEPROM
    eeprom_write_byte((uint8_t*)EEPROM_TIME_CORRECTED_FLAG, TIME_CORRECTION_MAGIC);
    
    uart_send_string("[INFO] Time correction applied successfully\r\n");
    
    _delay_ms(RTC_SETUP_DELAY_MS);
}

void system_scan_and_report_devices(void) {
    uint8_t found_devices[10];
    uint8_t num_devices;
    
    uart_send_string("\r\n=== I2C Device Scanner ===\r\n");
    
    // Scan I2C bus
    num_devices = i2c_scan_bus(found_devices, 10);
    
    uart_send_string("Found ");
    uart_send_hex(num_devices);
    uart_send_string(" device(s):\r\n");
    
    // Print found devices
    for (uint8_t i = 0; i < num_devices; i++) {
        uart_send_string("  0x");
        uart_send_hex(found_devices[i]);
        uart_newline();
    }
    
    // Check specific devices
    uart_send_string("\r\nChecking known devices:\r\n");
    
    if (i2c_device_present(MPU6050_ADDR)) {
        uart_send_string("  MPU6050 (0x68) - FOUND\r\n");
    } else {
        uart_send_string("  MPU6050 (0x68) - NOT FOUND\r\n");
    }
    
    if (i2c_device_present(DS3231_ADDR)) {
        uart_send_string("  DS3231 (0x68) - FOUND\r\n");
    } else {
        uart_send_string("  DS3231 (0x68) - NOT FOUND\r\n");
    }
    
    if (i2c_device_present(BME280_ADDR)) {
        uart_send_string("  BME280 (0x76) - FOUND\r\n");
    } else {
        uart_send_string("  BME280 (0x76) - NOT FOUND\r\n");
    }
    
    uart_send_string("\r\nScan complete!\r\n");
}

void system_main_loop(void) {
    const uint8_t LOOP_DELAY_MS = 50;  // Faster loop for button responsiveness
    const uint16_t LONG_PRESS_DURATION_MS = 2000;  // 2 seconds for long press
    static uint8_t ok_button_was_pressed_flag = 0;  // Track if OK was initially pressed
    static uint8_t long_press_triggered = 0;
    
    while (1) {
        // Update button states (debouncing)
        button_update();
        
        // Handle button presses
        if (button_was_pressed(BUTTON_NEXT)) {
            menu_next();
        }
        
        if (button_was_pressed(BUTTON_PREV)) {
            menu_prev();
        }
        
        // OK button - detect initial press
        if (button_was_pressed(BUTTON_OK)) {
            ok_button_was_pressed_flag = 1;  // Mark that button was pressed
        }
        
        // Check if button is being held
        if (ok_button_was_pressed_flag && button_is_pressed(BUTTON_OK)) {
            // Button is held down
            if (button_is_held(BUTTON_OK, LONG_PRESS_DURATION_MS) && !long_press_triggered) {
                // Long press detected
                menu_handle_ok_long_press();
                long_press_triggered = 1;
                ok_button_was_pressed_flag = 0;  // Clear flag
            }
        } else if (ok_button_was_pressed_flag && !button_is_pressed(BUTTON_OK)) {
            // Button was released before long press
            if (!long_press_triggered) {
                menu_handle_ok();  // Short press
            }
            ok_button_was_pressed_flag = 0;  // Clear flag
            long_press_triggered = 0;  // Reset for next press
        }
        
        // Update display based on current screen
        menu_update_display();
        
        _delay_ms(LOOP_DELAY_MS);
    }
}
