/**
 * @file i2c_scanner.h
 * @brief I2C bus scanner utility header
 */

#ifndef I2C_SCANNER_H
#define I2C_SCANNER_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Scan I2C bus for connected devices
 * @param found_devices Array to store found device addresses
 * @param max_devices Maximum number of devices to store
 * @return Number of devices found
 */
uint8_t i2c_scan_bus(uint8_t* found_devices, uint8_t max_devices);

/**
 * @brief Check if specific device responds on I2C bus
 * @param device_addr 7-bit device address to check
 * @return true if device responds, false otherwise
 */
bool i2c_device_present(uint8_t device_addr);

#endif // I2C_SCANNER_H