/**
 * @file ds3231.c
 * @brief DS3231 RTC driver implementation
 * 
 * Implements I2C communication with DS3231 real-time clock.
 */

#include "drivers/ds3231.h"
#include "drivers/i2c.h"
#include "config.h"

/**
 * @brief Convert BCD (Binary-Coded Decimal) to binary
 */
static uint8_t bcd_to_bin(uint8_t bcd) {
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

/**
 * @brief Convert binary to BCD
 */
static uint8_t bin_to_bcd(uint8_t bin) {
    return ((bin / 10) << 4) | (bin % 10);
}

int8_t ds3231_init(void) {
    uint8_t control = 0x00;  // Disable alarms, enable oscillator
    
    // Write control register
    if (i2c_write_byte(DS3231_ADDR, DS3231_REG_CONTROL, control) != I2C_SUCCES) {
        return -1;
    }
    
    // Clear status register
    uint8_t status = 0x00;
    if (i2c_write_byte(DS3231_ADDR, DS3231_REG_STATUS, status) != I2C_SUCCES) {
        return -1;
    }
    
    return 0;
}

int8_t ds3231_get_time(rtc_time_t* time) {
    uint8_t buffer[7];
    
    // Read all time registers at once (0x00-0x06)
    if (i2c_read(DS3231_ADDR, DS3231_REG_SECONDS, buffer, 7) != I2C_SUCCES) {
        return -1;
    }
    
    // DEBUG: Print raw I2C buffer
    uart_send_string("[RTC RAW] Sec=0x");
    uart_send_hex(buffer[0]);
    uart_send_string(" Min=0x");
    uart_send_hex(buffer[1]);
    uart_send_string(" Hr=0x");
    uart_send_hex(buffer[2]);
    uart_newline();
    
    // Convert BCD to binary
    time->seconds = bcd_to_bin(buffer[0] & 0x7F);  // Mask out CH bit
    time->minutes = bcd_to_bin(buffer[1] & 0x7F);
    time->hours   = bcd_to_bin(buffer[2] & 0x3F);  // 24-hour format, mask AM/PM bits
    time->day     = bcd_to_bin(buffer[3] & 0x07);
    time->date    = bcd_to_bin(buffer[4] & 0x3F);
    time->month   = bcd_to_bin(buffer[5] & 0x1F);  // Mask out century bit
    time->year    = bcd_to_bin(buffer[6]);
    
    return 0;
}

int8_t ds3231_set_time(const rtc_time_t* time) {
    uint8_t buffer[7];
    
    // Convert binary to BCD
    buffer[0] = bin_to_bcd(time->seconds) & 0x7F;  // Clear CH (Clock Halt) bit
    buffer[1] = bin_to_bcd(time->minutes);
    buffer[2] = bin_to_bcd(time->hours) & 0x3F;    // 24-hour format, clear 12/24 bit
    buffer[3] = bin_to_bcd(time->day);
    buffer[4] = bin_to_bcd(time->date);
    buffer[5] = bin_to_bcd(time->month);
    buffer[6] = bin_to_bcd(time->year);
    
    // Write all time registers at once
    if (i2c_write(DS3231_ADDR, DS3231_REG_SECONDS, buffer, 7) != I2C_SUCCES) {
        return -1;
    }
    
    // Ensure oscillator is enabled (clear EOSC bit in control register)
    uint8_t control;
    if (i2c_read_byte(DS3231_ADDR, DS3231_REG_CONTROL, &control) != I2C_SUCCES) {
        return -1;
    }
    control &= ~0x80;  // Clear EOSC bit (enable oscillator)
    if (i2c_write_byte(DS3231_ADDR, DS3231_REG_CONTROL, control) != I2C_SUCCES) {
        return -1;
    }
    
    return 0;
}

int8_t ds3231_get_temperature(int16_t* temp) {
    uint8_t buffer[2];
    
    // Read temperature registers (MSB and LSB)
    if (i2c_read(DS3231_ADDR, DS3231_REG_TEMP_MSB, buffer, 2) != I2C_SUCCES) {
        return -1;
    }
    
    // Combine MSB and LSB (10-bit value, 0.25°C per bit)
    // MSB = whole degrees, LSB upper 2 bits = fractional part
    int16_t temp_raw = (int16_t)(buffer[0] << 2) | (buffer[1] >> 6);
    
    // Handle negative temperatures (two's complement)
    if (temp_raw & 0x200) {
        temp_raw |= 0xFC00;  // Sign extend
    }
    
    *temp = temp_raw;  // Value is in 0.25°C units
    return 0;
}
