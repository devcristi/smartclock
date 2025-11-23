/**
 * @file i2c_scanner.c
 * @brief I2C bus scanner utility for device detection
 * 
 * Scans all possible I2C addresses (0x03 to 0x77) and reports which devices respond.
 * Useful for debugging hardware connections.
 */

#include "utils/i2c_scanner.h"
#include "drivers/i2c.h"
#include <avr/io.h>

/**
 * @brief Scan I2C bus for connected devices
 * @param found_devices Array to store found device addresses
 * @param max_devices Maximum number of devices to store
 * @return Number of devices found
 */
uint8_t i2c_scan_bus(uint8_t* found_devices, uint8_t max_devices) {
    uint8_t count = 0;
    uint8_t status;
    
    // Scan addresses 0x03 to 0x77 (valid 7-bit I2C range)
    for (uint8_t addr = 0x03; addr < 0x78; addr++) {
        // Try to send START + SLA+W
        TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
        
        // Wait for START condition
        while (!(TWCR & (1 << TWINT)));
        
        // Send address + Write bit
        TWDR = (addr << 1) | 0x00;
        TWCR = (1 << TWINT) | (1 << TWEN);
        
        // Wait for address transmission
        while (!(TWCR & (1 << TWINT)));
        
        // Check if device acknowledged
        status = TWSR & 0xF8;
        if (status == 0x18) {  // TW_MT_SLA_ACK - device responded
            if (count < max_devices) {
                found_devices[count++] = addr;
            }
        }
        
        // Send STOP condition
        TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
        
        // Small delay between attempts
        for (volatile uint16_t i = 0; i < 100; i++);
    }
    
    return count;
}

/**
 * @brief Check if specific device responds on I2C bus
 * @param device_addr 7-bit device address to check
 * @return true if device responds, false otherwise
 */
bool i2c_device_present(uint8_t device_addr) {
    uint8_t status;
    
    // Send START
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)));
    
    // Send SLA+W
    TWDR = (device_addr << 1) | 0x00;
    TWCR = (1 << TWINT) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)));
    
    status = TWSR & 0xF8;
    
    // Send STOP
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
    
    return (status == 0x18);  // TW_MT_SLA_ACK
}