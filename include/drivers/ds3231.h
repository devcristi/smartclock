/**
 * @file ds3231.h
 * @brief DS3231 Real-Time Clock (RTC) driver
 * 
 * High-precision I2C RTC with temperature-compensated crystal oscillator.
 * Provides time, date, and alarm functionality.
 */

#ifndef DS3231_H
#define DS3231_H

#include <stdint.h>

/* ==================== DS3231 Register Addresses ==================== */
#define DS3231_REG_SECONDS      0x00
#define DS3231_REG_MINUTES      0x01
#define DS3231_REG_HOURS        0x02
#define DS3231_REG_DAY          0x03
#define DS3231_REG_DATE         0x04
#define DS3231_REG_MONTH        0x05
#define DS3231_REG_YEAR         0x06
#define DS3231_REG_CONTROL      0x0E
#define DS3231_REG_STATUS       0x0F
#define DS3231_REG_TEMP_MSB     0x11

/**
 * @brief Time structure
 */
typedef struct {
    uint8_t seconds;    ///< 0-59
    uint8_t minutes;    ///< 0-59
    uint8_t hours;      ///< 0-23 (24-hour format)
    uint8_t day;        ///< 1-7 (day of week, 1=Sunday)
    uint8_t date;       ///< 1-31
    uint8_t month;      ///< 1-12
    uint8_t year;       ///< 0-99 (years since 2000)
} rtc_time_t;

/**
 * @brief Initialize DS3231 RTC
 * 
 * Configures RTC for normal operation.
 * 
 * @return 0 on success, -1 on I2C error
 */
int8_t ds3231_init(void);

/**
 * @brief Read current time from RTC
 * 
 * @param time Pointer to time structure to fill
 * @return 0 on success, -1 on I2C error
 */
int8_t ds3231_get_time(rtc_time_t* time);

/**
 * @brief Set RTC time
 * 
 * @param time Pointer to time structure with new values
 * @return 0 on success, -1 on I2C error
 */
int8_t ds3231_set_time(const rtc_time_t* time);

/**
 * @brief Read temperature from RTC (10-bit, 0.25°C resolution)
 * 
 * @param temp Pointer to store temperature (in 0.25°C units, e.g., 100 = 25.0°C)
 * @return 0 on success, -1 on I2C error
 */
int8_t ds3231_get_temperature(int16_t* temp);

#endif // DS3231_H
