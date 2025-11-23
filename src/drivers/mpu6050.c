/**
 * @file mpu6050.c
 * @brief MPU6050 accelerometer/gyroscope driver implementation
 */

#include "drivers/mpu6050.h"
#include "drivers/i2c.h"
#include <util/delay.h>
#include <stdlib.h>

// MPU6050 register addresses
#define MPU6050_REG_WHO_AM_I        0x75
#define MPU6050_REG_PWR_MGMT_1      0x6B
#define MPU6050_REG_PWR_MGMT_2      0x6C
#define MPU6050_REG_SMPLRT_DIV      0x19
#define MPU6050_REG_CONFIG          0x1A
#define MPU6050_REG_GYRO_CONFIG     0x1B
#define MPU6050_REG_ACCEL_CONFIG    0x1C
#define MPU6050_REG_INT_ENABLE      0x38
#define MPU6050_REG_ACCEL_XOUT_H    0x3B
#define MPU6050_REG_TEMP_OUT_H      0x41
#define MPU6050_REG_GYRO_XOUT_H     0x43

// Power management bits
#define MPU6050_PWR1_SLEEP_BIT      6
#define MPU6050_PWR1_DEVICE_RESET   7

// Expected WHO_AM_I value
#define MPU6050_WHO_AM_I_VALUE      0x68

// Calibration constants
#define TEMP_SENSITIVITY            340.0f
#define TEMP_OFFSET                 36.53f

// Previous accelerometer values for motion detection
static int16_t prev_accel_x = 0;
static int16_t prev_accel_y = 0;
static int16_t prev_accel_z = 0;
static uint8_t motion_initialized = 0;  // Flag to skip first reading

uint8_t mpu6050_init(void) {
    uint8_t who_am_i;
    
    // 1. Verify device identity
    if (i2c_read_byte(MPU6050_ADDRESS, MPU6050_REG_WHO_AM_I, &who_am_i) != 0) {
        return MPU6050_ERROR;
    }
    
    if (who_am_i != MPU6050_WHO_AM_I_VALUE) {
        return MPU6050_ERROR;  // Wrong device ID
    }
    
    // 2. Reset device
    if (i2c_write_byte(MPU6050_ADDRESS, MPU6050_REG_PWR_MGMT_1, 
                       (1 << MPU6050_PWR1_DEVICE_RESET)) != 0) {
        return MPU6050_ERROR;
    }
    _delay_ms(100);  // Wait for reset to complete
    
    // 3. Wake up device (clear sleep bit)
    if (i2c_write_byte(MPU6050_ADDRESS, MPU6050_REG_PWR_MGMT_1, 0x00) != 0) {
        return MPU6050_ERROR;
    }
    _delay_ms(10);
    
    // 4. Set sample rate divider (1kHz / (1 + 7) = 125Hz)
    if (i2c_write_byte(MPU6050_ADDRESS, MPU6050_REG_SMPLRT_DIV, 0x07) != 0) {
        return MPU6050_ERROR;
    }
    
    // 5. Configure accelerometer (±2g range)
    if (i2c_write_byte(MPU6050_ADDRESS, MPU6050_REG_ACCEL_CONFIG, 0x00) != 0) {
        return MPU6050_ERROR;
    }
    
    // 6. Configure gyroscope (±250°/s range)
    if (i2c_write_byte(MPU6050_ADDRESS, MPU6050_REG_GYRO_CONFIG, 0x00) != 0) {
        return MPU6050_ERROR;
    }
    
    // 7. Configure low-pass filter (bandwidth ~94Hz)
    if (i2c_write_byte(MPU6050_ADDRESS, MPU6050_REG_CONFIG, 0x02) != 0) {
        return MPU6050_ERROR;
    }
    
    return MPU6050_OK;
}

uint8_t mpu6050_read_data(mpu6050_data_t* data) {
    uint8_t buffer[14];
    
    // Read all 14 registers (accel + temp + gyro) in one burst
    if (i2c_read_bytes(MPU6050_ADDRESS, MPU6050_REG_ACCEL_XOUT_H, buffer, 14) != 0) {
        return MPU6050_ERROR;
    }
    
    // Parse accelerometer data (big-endian)
    data->accel_x = (int16_t)((buffer[0] << 8) | buffer[1]);
    data->accel_y = (int16_t)((buffer[2] << 8) | buffer[3]);
    data->accel_z = (int16_t)((buffer[4] << 8) | buffer[5]);
    
    // Parse temperature data
    data->temperature = (int16_t)((buffer[6] << 8) | buffer[7]);
    
    // Parse gyroscope data
    data->gyro_x = (int16_t)((buffer[8] << 8) | buffer[9]);
    data->gyro_y = (int16_t)((buffer[10] << 8) | buffer[11]);
    data->gyro_z = (int16_t)((buffer[12] << 8) | buffer[13]);
    
    return MPU6050_OK;
}

uint8_t mpu6050_read_accel(int16_t* accel_x, int16_t* accel_y, int16_t* accel_z) {
    uint8_t buffer[6];
    
    // Read 6 accelerometer registers
    if (i2c_read_bytes(MPU6050_ADDRESS, MPU6050_REG_ACCEL_XOUT_H, buffer, 6) != 0) {
        return MPU6050_ERROR;
    }
    
    // Parse data (big-endian)
    *accel_x = (int16_t)((buffer[0] << 8) | buffer[1]);
    *accel_y = (int16_t)((buffer[2] << 8) | buffer[3]);
    *accel_z = (int16_t)((buffer[4] << 8) | buffer[5]);
    
    return MPU6050_OK;
}

uint8_t mpu6050_is_motion_detected(void) {
    int16_t accel_x, accel_y, accel_z;
    
    if (mpu6050_read_accel(&accel_x, &accel_y, &accel_z) != MPU6050_OK) {
        return 0;  // Error reading sensor
    }
    
    // Initialize previous values on first call
    if (!motion_initialized) {
        prev_accel_x = accel_x;
        prev_accel_y = accel_y;
        prev_accel_z = accel_z;
        motion_initialized = 1;
        return 0;  // No motion on first reading
    }
    
    // Calculate absolute differences from previous reading
    int16_t diff_x = abs(accel_x - prev_accel_x);
    int16_t diff_y = abs(accel_y - prev_accel_y);
    int16_t diff_z = abs(accel_z - prev_accel_z);
    
    // Update previous values
    prev_accel_x = accel_x;
    prev_accel_y = accel_y;
    prev_accel_z = accel_z;
    
    // Motion detected if X or Y axis exceeds threshold
    // Z axis excluded because gravity causes natural variations
    if (diff_x > MPU6050_MOTION_THRESHOLD || 
        diff_y > MPU6050_MOTION_THRESHOLD) {
        return 1;
    }
    
    return 0;
}

uint8_t mpu6050_sleep(void) {
    // Set sleep bit in PWR_MGMT_1 register
    uint8_t pwr_mgmt;
    
    // Read current power management register
    if (i2c_read_byte(MPU6050_ADDRESS, MPU6050_REG_PWR_MGMT_1, &pwr_mgmt) != 0) {
        return MPU6050_ERROR;
    }
    
    // Set sleep bit
    pwr_mgmt |= (1 << MPU6050_PWR1_SLEEP_BIT);
    
    // Write back
    if (i2c_write_byte(MPU6050_ADDRESS, MPU6050_REG_PWR_MGMT_1, pwr_mgmt) != 0) {
        return MPU6050_ERROR;
    }
    
    return MPU6050_OK;
}

uint8_t mpu6050_wakeup(void) {
    // Clear sleep bit in PWR_MGMT_1 register
    uint8_t pwr_mgmt;
    
    // Read current power management register
    if (i2c_read_byte(MPU6050_ADDRESS, MPU6050_REG_PWR_MGMT_1, &pwr_mgmt) != 0) {
        return MPU6050_ERROR;
    }
    
    // Clear sleep bit
    pwr_mgmt &= ~(1 << MPU6050_PWR1_SLEEP_BIT);
    
    // Write back
    if (i2c_write_byte(MPU6050_ADDRESS, MPU6050_REG_PWR_MGMT_1, pwr_mgmt) != 0) {
        return MPU6050_ERROR;
    }
    
    _delay_ms(10);  // Wait for sensor to stabilize
    
    return MPU6050_OK;
}

int16_t mpu6050_get_temperature_celsius(const mpu6050_data_t* data) {
    // Formula from datasheet: Temp = (raw / 340) + 36.53
    // Return value × 100 for fixed-point (e.g., 2345 = 23.45°C)
    float temp = ((float)data->temperature / TEMP_SENSITIVITY) + TEMP_OFFSET;
    return (int16_t)(temp * 100.0f);
}
