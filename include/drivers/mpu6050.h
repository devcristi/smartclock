/**
 * @file mpu6050.h
 * @brief MPU6050 accelerometer/gyroscope driver
 */

#ifndef MPU6050_H
#define MPU6050_H

#include <stdint.h>

// MPU6050 I2C address (AD0 pin HIGH = 3.3V)
#define MPU6050_ADDRESS         0x69

// Return codes
#define MPU6050_OK              0
#define MPU6050_ERROR           1

// Motion detection threshold (arbitrary units, tune as needed)
// Increased from 40 to 200 to reduce false positives from sensor noise
#define MPU6050_MOTION_THRESHOLD    200

/**
 * @brief MPU6050 accelerometer data structure
 */
typedef struct {
    int16_t accel_x;    // X-axis acceleration (raw 16-bit value)
    int16_t accel_y;    // Y-axis acceleration (raw 16-bit value)
    int16_t accel_z;    // Z-axis acceleration (raw 16-bit value)
    int16_t gyro_x;     // X-axis gyroscope (raw 16-bit value)
    int16_t gyro_y;     // Y-axis gyroscope (raw 16-bit value)
    int16_t gyro_z;     // Z-axis gyroscope (raw 16-bit value)
    int16_t temperature; // Temperature (raw 16-bit value)
} mpu6050_data_t;

/**
 * @brief Initialize MPU6050 sensor
 * 
 * Configures power management, sample rate, and interrupt settings
 * 
 * @return MPU6050_OK on success, MPU6050_ERROR on failure
 */
uint8_t mpu6050_init(void);

/**
 * @brief Read all sensor data from MPU6050
 * 
 * @param data Pointer to structure to store sensor readings
 * @return MPU6050_OK on success, MPU6050_ERROR on failure
 */
uint8_t mpu6050_read_data(mpu6050_data_t* data);

/**
 * @brief Read only accelerometer data
 * 
 * @param accel_x Pointer to store X-axis acceleration
 * @param accel_y Pointer to store Y-axis acceleration
 * @param accel_z Pointer to store Z-axis acceleration
 * @return MPU6050_OK on success, MPU6050_ERROR on failure
 */
uint8_t mpu6050_read_accel(int16_t* accel_x, int16_t* accel_y, int16_t* accel_z);

/**
 * @brief Check if motion is detected
 * 
 * Compares acceleration magnitude against threshold
 * 
 * @return 1 if motion detected, 0 otherwise
 */
uint8_t mpu6050_is_motion_detected(void);

/**
 * @brief Put MPU6050 into sleep mode (low power)
 * 
 * @return MPU6050_OK on success, MPU6050_ERROR on failure
 */
uint8_t mpu6050_sleep(void);

/**
 * @brief Wake up MPU6050 from sleep mode
 * 
 * @return MPU6050_OK on success, MPU6050_ERROR on failure
 */
uint8_t mpu6050_wakeup(void);

/**
 * @brief Get temperature in degrees Celsius
 * 
 * @param data Pointer to MPU6050 data structure
 * @return Temperature in degrees Celsius (×100, e.g., 2345 = 23.45°C)
 */
int16_t mpu6050_get_temperature_celsius(const mpu6050_data_t* data);

#endif // MPU6050_H
