// *@file i2c.h
//* @brief I2C driver definitions

#ifndef I2C_h
#define I2C_H

#include <stdint.h>
#include <stdbool.h>

// *i2c status codes
#define I2C_SUCCES 0x00 // no error
#define I2C_ERROR_START  0x01 // start condition error
#define I2C_ERROR_SLAW 0X02 // SLA+W not acknowledged
#define I2C_ERROR_DATA 0x03 // data byte not acknowledged
#define I2C_ERROR_SLAR 0x04 // SLA+R not acknowledged
#define I2c_ERROR_TIMEOUT 0x05 // communication timeout

// * i2c clock speeds

#define I2C_SPEED_100KHZ 100000UL //standard
#define I2C_SPEED_400KHZ 400000UL // fast

/**
 * @brief Initialize I2C interface
 * @param speed Clock speed in Hz (use I2C_SPEED_100KHZ or I2C_SPEED_400KHZ)
 */

 void i2c_init(uint32_t speed);

 /**
 * @brief Write single byte to I2C device register
 * @param device_addr 7-bit I2C device address
 * @param reg_addr Register address to write to
 * @param data Byte to write
 * @return I2C_SUCCESS on success, error code otherwise
 */

uint8_t i2c_write_byte(uint8_t device_addr, uint8_t reg_addr, uint8_t data);

/**
 * @brief Write multiple bytes to I2C device
 * @param device_addr 7-bit I2C device address
 * @param reg_addr Starting register address
 * @param data Pointer to data buffer
 * @param length Number of bytes to write
 * @return I2C_SUCCESS on success, error code otherwise
 */
uint8_t i2c_write(uint8_t device_addr, uint8_t reg_addr, const uint8_t* data, uint8_t length);

/**
 * @brief Read single byte from I2C device register
 * @param device_addr 7-bit I2C device address
 * @param reg_addr Register address to read from
 * @param data Pointer to store received byte
 * @return I2C_SUCCESS on success, error code otherwise
 */
uint8_t i2c_read_byte(uint8_t device_addr, uint8_t reg_addr, uint8_t* data);

/**
 * @brief Read multiple bytes from I2C device
 * @param device_addr 7-bit I2C device address
 * @param reg_addr Starting register address
 * @param data Pointer to buffer for received data
 * @param length Number of bytes to read
 * @return I2C_SUCCESS on success, error code otherwise
 */
uint8_t i2c_read(uint8_t device_addr, uint8_t reg_addr, uint8_t* data, uint8_t length);

// Alias for compatibility
#define i2c_read_bytes i2c_read

/**
 * @brief Send single raw byte to I2C device (no register addressing)
 * 
 * Used for devices like PCF8574 I/O expander that don't use register addresses.
 * Sends: START | ADDR+W | DATA | STOP
 * 
 * @param device_addr 7-bit I2C device address
 * @param data Byte to send
 * @return I2C_SUCCESS on success, error code otherwise
 */
uint8_t i2c_send_byte_raw(uint8_t device_addr, uint8_t data);

#endif // I2C_H