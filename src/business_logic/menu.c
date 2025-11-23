/**
 * @file menu.c
 * @brief Menu system implementation
 */

#include "business_logic/menu.h"
#include "drivers/lcd_i2c.h"
#include "drivers/ds3231.h"
#include "drivers/timer.h"
#include "drivers/buzzer.h"
#include "drivers/bme280.h"
#include "drivers/mpu6050.h"
#include "drivers/uart.h"
#include <string.h>
#include <avr/io.h>
#include <util/delay.h>

// Display formatting constants
#define LCD_LINE_FIRST              0
#define LCD_LINE_SECOND             1
#define LCD_COLUMN_START            0
#define LCD_WIDTH                   16
#define DECIMAL_BASE                10
#define ASCII_DIGIT_OFFSET          '0'
#define TIME_SEPARATOR              ':'
#define DATE_SEPARATOR              '/'

// Stopwatch state
static uint32_t stopwatch_start_time = 0;
static uint32_t stopwatch_elapsed_ms = 0;
static uint8_t stopwatch_running = 0;

// Alarm state
static uint8_t alarm_hour = 7;
static uint8_t alarm_minute = 0;
static uint8_t alarm_enabled = 0;
static uint8_t alarm_edit_mode = 0;  // 0=normal, 1=editing hour, 2=editing minute
static uint8_t alarm_triggered = 0;  // Flag when alarm goes off
static uint8_t alarm_buzzer_state = 0;  // Track buzzer on/off state
static uint8_t alarm_snoozed = 0;  // Flag when alarm is snoozed
static uint32_t alarm_snooze_time = 0;  // Time when snooze was activated
static uint8_t alarm_dismissed = 0;  // Flag to prevent re-trigger in same minute

// Snooze duration constant
#define SNOOZE_DURATION_MS 5000  // 5 seconds

// Current screen
static screen_id_t current_screen = SCREEN_DATETIME;

void menu_init(void) {
    current_screen = SCREEN_DATETIME;
    stopwatch_start_time = 0;
    stopwatch_elapsed_ms = 0;
    stopwatch_running = 0;
    alarm_hour = 7;
    alarm_minute = 0;
    alarm_enabled = 0;
    alarm_edit_mode = 0;
    alarm_triggered = 0;
}

void menu_next(void) {
    // If alarm is ringing, snooze it
    if (alarm_triggered) {
        alarm_triggered = 0;
        alarm_snoozed = 1;
        alarm_snooze_time = timer_millis();
        buzzer_off();
        alarm_buzzer_state = 0;
        lcd_clear();
        return;
    }
    
    if (current_screen == SCREEN_ALARM && alarm_edit_mode > 0) {
        // In alarm edit mode, increment value
        if (alarm_edit_mode == 1) {
            // Editing hour
            alarm_hour = (alarm_hour + 1) % 24;
        } else if (alarm_edit_mode == 2) {
            // Editing minute
            alarm_minute = (alarm_minute + 1) % 60;
        }
    } else {
        // Normal navigation
        current_screen = (current_screen + 1) % SCREEN_COUNT;
        lcd_clear();
    }
}

void menu_prev(void) {
    // If alarm is ringing, snooze it
    if (alarm_triggered) {
        alarm_triggered = 0;
        alarm_snoozed = 1;
        alarm_snooze_time = timer_millis();
        buzzer_off();
        alarm_buzzer_state = 0;
        lcd_clear();
        return;
    }
    
    if (current_screen == SCREEN_ALARM && alarm_edit_mode > 0) {
        // In alarm edit mode, decrement value
        if (alarm_edit_mode == 1) {
            // Editing hour
            if (alarm_hour == 0) {
                alarm_hour = 23;
            } else {
                alarm_hour--;
            }
        } else if (alarm_edit_mode == 2) {
            // Editing minute
            if (alarm_minute == 0) {
                alarm_minute = 59;
            } else {
                alarm_minute--;
            }
        }
    } else {
        // Normal navigation
        if (current_screen == 0) {
            current_screen = SCREEN_COUNT - 1;
        } else {
            current_screen--;
        }
        lcd_clear();
    }
}

screen_id_t menu_get_current_screen(void) {
    return current_screen;
}

void menu_handle_ok(void) {
    uart_send_string("[DEBUG] OK button pressed\r\n");
    
    // If alarm is ringing, stop it completely (works on ANY screen)
    if (alarm_triggered) {
        uart_send_string("[DEBUG] Stopping alarm\r\n");
        alarm_triggered = 0;
        alarm_snoozed = 0;
        alarm_dismissed = 1;  // Mark as dismissed to prevent re-trigger
        buzzer_off();
        alarm_buzzer_state = 0;
        lcd_clear();
        return;
    }
    
    switch (current_screen) {
        case SCREEN_STOPWATCH:
            // Toggle stopwatch start/stop
            if (stopwatch_running) {
                // Stop: save elapsed time
                stopwatch_elapsed_ms += timer_millis() - stopwatch_start_time;
                stopwatch_running = 0;
            } else {
                // Start: record start time
                stopwatch_start_time = timer_millis();
                stopwatch_running = 1;
            }
            break;
            
        case SCREEN_ALARM:
            // Short press: cycle through edit states or toggle alarm
            if (alarm_edit_mode == 0) {
                // Not in edit mode: toggle alarm on/off
                alarm_enabled = !alarm_enabled;
                alarm_triggered = 0;  // Clear triggered flag when toggling
            } else if (alarm_edit_mode == 1) {
                // Editing hour: move to minute
                alarm_edit_mode = 2;
                lcd_clear();
            } else if (alarm_edit_mode == 2) {
                // Editing minute: save and exit
                alarm_edit_mode = 0;
                lcd_clear();
            }
            break;
            
        case SCREEN_DATETIME:
            // No action for datetime screen
            break;
            
        default:
            break;
    }
}

void menu_handle_ok_long_press(void) {
    switch (current_screen) {
        case SCREEN_STOPWATCH:
            // Reset stopwatch on long press
            stopwatch_elapsed_ms = 0;
            stopwatch_running = 0;
            stopwatch_start_time = timer_millis();
            lcd_clear();  // Clear display to show reset
            break;
            
        case SCREEN_ALARM:
            // Long press: enter alarm edit mode
            if (alarm_edit_mode == 0) {
                // Enter edit mode - start with hour
                alarm_edit_mode = 1;
                lcd_clear();
            }
            break;
            
        case SCREEN_DATETIME:
            // No action for datetime screen
            break;
            
        default:
            break;
    }
}

// Helper function to format 2-digit number
static void print_two_digits(uint8_t value) {
    lcd_putc(ASCII_DIGIT_OFFSET + (value / DECIMAL_BASE));
    lcd_putc(ASCII_DIGIT_OFFSET + (value % DECIMAL_BASE));
}

// Helper function to center text on LCD line
static void lcd_print_centered(const char* text, uint8_t line) {
    uint8_t text_length = strlen(text);
    uint8_t start_column;
    
    // Calculate starting column for centered text
    if (text_length >= LCD_WIDTH) {
        start_column = 0;  // Text too long, start at beginning
    } else {
        start_column = (LCD_WIDTH - text_length) / 2;
    }
    
    // Clear the line and print centered text
    lcd_set_cursor(0, line);
    
    // Print leading spaces
    for (uint8_t i = 0; i < start_column; i++) {
        lcd_putc(' ');
    }
    
    // Print the text
    lcd_print(text);
    
    // Print trailing spaces to fill the line
    uint8_t remaining_spaces = LCD_WIDTH - start_column - text_length;
    for (uint8_t i = 0; i < remaining_spaces; i++) {
        lcd_putc(' ');
    }
}

// Helper function to format 3-digit number
static void print_three_digits(uint16_t value) {
    lcd_putc(ASCII_DIGIT_OFFSET + (value / 100));
    lcd_putc(ASCII_DIGIT_OFFSET + ((value / 10) % 10));
    lcd_putc(ASCII_DIGIT_OFFSET + (value % 10));
}

// Alarm check and update function - called every display update
static void alarm_check_and_update(void) {
    rtc_time_t current_time;
    
    // Get current time once for all checks
    if (ds3231_get_time(&current_time) != 0) {
        return;  // Error reading time
    }
    
    // Reset dismissed flag when minute changes
    if (current_time.minutes != alarm_minute) {
        alarm_dismissed = 0;
    }
    
    // Check if snooze time has elapsed
    if (alarm_snoozed) {
        if (timer_millis() - alarm_snooze_time >= SNOOZE_DURATION_MS) {
            // Snooze time is up, re-trigger alarm
            uart_send_string("[DEBUG] Snooze ended, re-triggering\r\n");
            alarm_snoozed = 0;
            alarm_triggered = 1;
            alarm_dismissed = 0;  // Allow re-trigger after snooze
            alarm_buzzer_state = 0;  // Reset buzzer state for fresh start
        }
    }
    
    // Check if alarm should trigger (only if not dismissed)
    if (alarm_enabled && !alarm_triggered && !alarm_snoozed && !alarm_dismissed && alarm_edit_mode == 0) {
        // Trigger alarm when hour and minute match
        if (current_time.hours == alarm_hour && 
            current_time.minutes == alarm_minute) {
            uart_send_string("[DEBUG] ALARM TRIGGERED!\r\n");
            alarm_triggered = 1;
            alarm_buzzer_state = 0;  // Reset buzzer state
        }
    }
    
    // Keep buzzer sounding while alarm is triggered
    if (alarm_triggered) {
        // Simple beep-beep pattern: 300ms on, 300ms off
        uint8_t should_beep = (timer_millis() / 300) % 2;
        
        if (should_beep && !alarm_buzzer_state) {
            // Turn ON buzzer
            buzzer_on(1000);  // 1kHz beep
            alarm_buzzer_state = 1;
        } else if (!should_beep && alarm_buzzer_state) {
            // Turn OFF buzzer
            buzzer_off();
            alarm_buzzer_state = 0;
        }
        
        // Auto-stop if minute changes
        if (current_time.minutes != alarm_minute) {
            alarm_triggered = 0;
            alarm_snoozed = 0;
            alarm_dismissed = 1;  // Prevent re-trigger
            buzzer_off();
            alarm_buzzer_state = 0;
        }
    } else {
        // Make sure buzzer is off when alarm not triggered
        if (alarm_buzzer_state) {
            buzzer_off();
            alarm_buzzer_state = 0;
        }
    }
}

static void display_datetime_screen(void) {
    rtc_time_t current_time;
    
    if (ds3231_get_time(&current_time) == 0) {
        // Line 0: Time: HH:MM
        lcd_set_cursor(LCD_COLUMN_START, LCD_LINE_FIRST);
        lcd_print("Time: ");
        print_two_digits(current_time.hours);
        lcd_putc(TIME_SEPARATOR);
        print_two_digits(current_time.minutes);
        lcd_print("   ");  // Clear remaining characters (wenvhere seconds were)
        
        // Line 1: Date: DD/MM/20YY
        lcd_set_cursor(LCD_COLUMN_START, LCD_LINE_SECOND);
        lcd_print("Date: ");
        print_two_digits(current_time.date);
        lcd_putc(DATE_SEPARATOR);
        print_two_digits(current_time.month);
        lcd_putc(DATE_SEPARATOR);
        lcd_print("20");
        print_two_digits(current_time.year);
    }
}

static void display_stopwatch_screen(void) {
    // Calculate current elapsed time
    uint32_t current_ms = stopwatch_elapsed_ms;
    if (stopwatch_running) {
        current_ms += timer_millis() - stopwatch_start_time;
    }
    
    // Calculate display values
    uint32_t total_seconds = current_ms / 1000;
    uint16_t milliseconds = current_ms % 1000;
    uint8_t seconds = total_seconds % 60;
    uint8_t minutes = (total_seconds / 60) % 60;
    uint8_t hours = (total_seconds / 3600) % 100;  // Cap at 99 hours
    
    // Line 0: Stopwatch label + status
    lcd_set_cursor(LCD_COLUMN_START, LCD_LINE_FIRST);
    lcd_print("Stopwatch");
    lcd_set_cursor(11, LCD_LINE_FIRST);
    if (stopwatch_running) {
        lcd_print("RUN  ");
    } else {
        lcd_print("STOP ");
    }
    
    // Line 1: HH:MM:SS.mmm format (or MM:SS.mmm if < 1 hour)
    lcd_set_cursor(LCD_COLUMN_START, LCD_LINE_SECOND);
    
    if (hours > 0) {
        // Show HH:MM:SS
        print_two_digits(hours);
        lcd_putc(TIME_SEPARATOR);
        print_two_digits(minutes);
        lcd_putc(TIME_SEPARATOR);
        print_two_digits(seconds);
    } else {
        // Show MM:SS.mmm
        print_two_digits(minutes);
        lcd_putc(TIME_SEPARATOR);
        print_two_digits(seconds);
        lcd_putc('.');
        print_three_digits(milliseconds);
    }
}

static void display_alarm_screen(void) {
    // Line 0: "Alarm" + status (ON/OFF/EDIT)
    lcd_set_cursor(LCD_COLUMN_START, LCD_LINE_FIRST);
    lcd_print("Alarm");
    lcd_set_cursor(8, LCD_LINE_FIRST);
    
    if (alarm_edit_mode > 0) {
        lcd_print("EDIT");
    } else if (alarm_enabled) {
        lcd_print("ON  ");
    } else {
        lcd_print("OFF ");
    }
    
    // Line 1: Alarm time HH:MM with blinking cursor during edit
    lcd_set_cursor(LCD_COLUMN_START, LCD_LINE_SECOND);
    
    // Show hour (blink if editing)
    if (alarm_edit_mode == 1 && (timer_millis() / 500) % 2 == 0) {
        lcd_print("  ");  // Blink hour
    } else {
        print_two_digits(alarm_hour);
    }
    
    lcd_putc(TIME_SEPARATOR);
    
    // Show minute (blink if editing)
    if (alarm_edit_mode == 2 && (timer_millis() / 500) % 2 == 0) {
        lcd_print("  ");  // Blink minute
    } else {
        print_two_digits(alarm_minute);
    }
    
    // Note: Alarm logic moved to alarm_check_and_update() 
    // which is called from menu_update_display()
}

static void display_motion_screen(void) {
    mpu6050_data_t motion_data;
    
    if (mpu6050_read_data(&motion_data) == MPU6050_OK) {
        // Line 0: Motion status + temperature
        lcd_set_cursor(LCD_COLUMN_START, LCD_LINE_FIRST);
        
        if (mpu6050_is_motion_detected()) {
            lcd_print("MOTION! ");
        } else {
            lcd_print("Still   ");
        }
        
        // Temperature from MPU6050 (round to 1 decimal)
        int16_t temp_x100 = mpu6050_get_temperature_celsius(&motion_data);
        
        // Round to nearest 0.5°C (50 units in x100 scale)
        // Examples: 2865 → 2850 (28.5), 2845 → 2850 (28.5), 2825 → 2800 (28.0)
        int16_t temp_rounded = ((temp_x100 + 25) / 50) * 50;
        
        int16_t temp_whole = temp_rounded / 100;
        uint8_t temp_frac = (temp_rounded % 100) / 10;  // Only first decimal
        
        if (temp_whole < 0) {
            lcd_putc('-');
            temp_whole = -temp_whole;
        }
        print_two_digits(temp_whole);
        lcd_putc('.');
        lcd_putc(ASCII_DIGIT_OFFSET + temp_frac);  // Single digit
        lcd_putc('C');
        lcd_putc(' ');  // Clear extra character
        
        // Line 1: Accelerometer values (simplified)
        lcd_set_cursor(LCD_COLUMN_START, LCD_LINE_SECOND);
        lcd_print("X:");
        
        // Show X acceleration (divide by 1000 to get approximate g-force × 10)
        int16_t accel_g_x10 = motion_data.accel_x / 1000;
        if (accel_g_x10 < 0) {
            lcd_putc('-');
            accel_g_x10 = -accel_g_x10;
        } else {
            lcd_putc('+');
        }
        lcd_putc(ASCII_DIGIT_OFFSET + (accel_g_x10 / 10));
        lcd_putc('.');
        lcd_putc(ASCII_DIGIT_OFFSET + (accel_g_x10 % 10));
        
        lcd_print(" Y:");
        
        int16_t accel_g_y10 = motion_data.accel_y / 1000;
        if (accel_g_y10 < 0) {
            lcd_putc('-');
            accel_g_y10 = -accel_g_y10;
        } else {
            lcd_putc('+');
        }
        lcd_putc(ASCII_DIGIT_OFFSET + (accel_g_y10 / 10));
        lcd_putc('.');
        lcd_putc(ASCII_DIGIT_OFFSET + (accel_g_y10 % 10));
        
    } else {
        // Error reading sensor
        lcd_set_cursor(LCD_COLUMN_START, LCD_LINE_FIRST);
        lcd_print("Motion Sensor");
        lcd_set_cursor(LCD_COLUMN_START, LCD_LINE_SECOND);
        lcd_print("Error");
    }
}

void menu_update_display(void) {
    // Check alarm status and update buzzer (runs on ALL screens)
    alarm_check_and_update();
    
    // If alarm is ringing, show RINGING message on ALL screens
    if (alarm_triggered) {
        // Blinking RINGING message (500ms interval)
        if ((timer_millis() / 500) % 2 == 0) {
            lcd_print_centered("RINGING!!!", LCD_LINE_FIRST);
            lcd_print_centered("Press OK Stop", LCD_LINE_SECOND);
        } else {
            // Blank screen for blink effect
            lcd_print_centered("", LCD_LINE_FIRST);
            lcd_print_centered("", LCD_LINE_SECOND);
        }
        return;  // Skip normal screen display
    }
    
    switch (current_screen) {
        case SCREEN_DATETIME:
            display_datetime_screen();
            break;
            
        case SCREEN_STOPWATCH:
            display_stopwatch_screen();
            break;
            
        case SCREEN_ALARM:
            display_alarm_screen();
            break;
            
        case SCREEN_MOTION:
            display_motion_screen();
            break;

        
            
        default:
            lcd_clear();
            lcd_print("Unknown Screen");
            break;
    }
}
