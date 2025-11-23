/**
 * @file bme280.h
 * @brief BME280 temperature, humidity, and pressure sensor driver
 */

#ifndef BME280_H
#define BME280_H

#include <stdint.h>

// BME280 I2C address
#define BME280_I2C_ADDRESS      0x76

// BME280 status codes
#define BME280_OK               0
#define BME280_ERROR            1

// BME280 measurement data structure
typedef struct {
    int16_t temperature_celsius;    // Temperature in degrees Celsius (divide by 100 for actual value)
    uint16_t humidity_percent;      // Humidity in % (divide by 100 for actual value)
    uint32_t pressure_pa;           // Pressure in Pascals
} bme280_data_t;

/**
 * @brief Initialize BME280 sensor
 * @return BME280_OK on success, BME280_ERROR on failure
 */
uint8_t bme280_init(void);

/**
 * @brief Read temperature, humidity, and pressure from BME280
 * @param data Pointer to structure to store measurement data
 * @return BME280_OK on success, BME280_ERROR on failure
 */
uint8_t bme280_read_data(bme280_data_t* data);

#endif // BME280_H
