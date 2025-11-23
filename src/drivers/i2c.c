/**
 * @file i2c.c
 * @brief I2C (TWI) driver implementation for ATmega2560
 * 
 * Implements hardware I2C communication using the TWI peripheral.
 * Supports 100kHz and 400kHz clock speeds.
 */

#include "drivers/i2c.h"
#include "config.h"
#include <avr/io.h>
#include <util/delay.h>

/* ==================== TWI Status Codes (from datasheet) ==================== */
#define TW_START         0x08  ///< START condition transmitted
#define TW_REP_START     0x10  ///< Repeated START condition transmitted
#define TW_MT_SLA_ACK    0x18  ///< SLA+W transmitted, ACK received
#define TW_MT_SLA_NACK   0x20  ///< SLA+W transmitted, NACK received
#define TW_MT_DATA_ACK   0x28  ///< Data transmitted, ACK received
#define TW_MT_DATA_NACK  0x30  ///< Data transmitted, NACK received
#define TW_MR_SLA_ACK    0x40  ///< SLA+R transmitted, ACK received
#define TW_MR_SLA_NACK   0x48  ///< SLA+R transmitted, NACK received
#define TW_MR_DATA_ACK   0x50  ///< Data received, ACK returned
#define TW_MR_DATA_NACK  0x58  ///< Data received, NACK returned

/* ==================== TWI Control Register Bits ==================== */
#define TWINT  7  ///< Interrupt flag
#define TWEA   6  ///< Enable acknowledge
#define TWSTA  5  ///< START condition
#define TWSTO  4  ///< STOP condition
#define TWWC   3  ///< Write collision flag
#define TWEN   2  ///< TWI enable
#define TWIE   0  ///< Interrupt enable

/* ==================== Helper Macros ==================== */
#define TW_STATUS   (TWSR & 0xF8)  ///< Mask prescaler bits to get status
#define TIMEOUT_MS  100            ///< I2C operation timeout in milliseconds

/**
 * @brief Wait for TWI operation to complete
 * @return true if completed, false if timeout
 */
static bool i2c_wait_for_complete(void) {
    uint16_t timeout = 0;
    while (!(TWCR & (1 << TWINT))) {
        _delay_us(10);
        if (++timeout > (TIMEOUT_MS * 100)) {
            return false;  // Timeout occurred
        }
    }
    return true;
}

/**
 * @brief Send START condition
 * @return I2C_SUCCESS or I2C_ERROR_START
 */
static uint8_t i2c_start(void) {
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    
    if (!i2c_wait_for_complete()) {
        return I2c_ERROR_TIMEOUT;
    }
    
    if (TW_STATUS != TW_START && TW_STATUS != TW_REP_START) {
        return I2C_ERROR_START;
    }
    
    return I2C_SUCCES;
}

/**
 * @brief Send STOP condition
 */
static void i2c_stop(void) {
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
    _delay_us(10);  // Wait for STOP to complete
}

/**
 * @brief Write byte to I2C bus
 * @param data Byte to transmit
 * @return I2C_SUCCESS or error code
 */
static uint8_t i2c_write_internal(uint8_t data) {
    TWDR = data;
    TWCR = (1 << TWINT) | (1 << TWEN);
    
    if (!i2c_wait_for_complete()) {
        return I2c_ERROR_TIMEOUT;
    }
    
    return I2C_SUCCES;
}

/**
 * @brief Read byte from I2C bus with ACK
 * @return Received byte
 */
static uint8_t i2c_read_ack(void) {
    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA);
    i2c_wait_for_complete();
    return TWDR;
}

/**
 * @brief Read byte from I2C bus with NACK
 * @return Received byte
 */
static uint8_t i2c_read_nack(void) {
    TWCR = (1 << TWINT) | (1 << TWEN);
    i2c_wait_for_complete();
    return TWDR;
}

/* ==================== Public Functions ==================== */

void i2c_init(uint32_t speed) {
    // Calculate bit rate register value
    // SCL frequency = F_CPU / (16 + 2 * TWBR * Prescaler)
    // For prescaler = 1: TWBR = ((F_CPU / speed) - 16) / 2
    
    TWSR = 0x00;  // Prescaler = 1
    
    if (speed == I2C_SPEED_400KHZ) {
        TWBR = ((F_CPU / 400000UL) - 16) / 2;
    } else {
        TWBR = ((F_CPU / 100000UL) - 16) / 2;  // Default to 100kHz
    }
    
    TWCR = (1 << TWEN);  // Enable TWI
}

uint8_t i2c_write_byte(uint8_t device_addr, uint8_t reg_addr, uint8_t data) {
    uint8_t status;
    
    // START condition
    status = i2c_start();
    if (status != I2C_SUCCES) {
        i2c_stop();
        return status;
    }
    
    // Send SLA+W
    status = i2c_write_internal((device_addr << 1) | 0x00);
    if (status != I2C_SUCCES || TW_STATUS != TW_MT_SLA_ACK) {
        i2c_stop();
        return I2C_ERROR_SLAW;
    }
    
    // Send register address
    status = i2c_write_internal(reg_addr);
    if (status != I2C_SUCCES || TW_STATUS != TW_MT_DATA_ACK) {
        i2c_stop();
        return I2C_ERROR_DATA;
    }
    
    // Send data
    status = i2c_write_internal(data);
    if (status != I2C_SUCCES || TW_STATUS != TW_MT_DATA_ACK) {
        i2c_stop();
        return I2C_ERROR_DATA;
    }
    
    i2c_stop();
    return I2C_SUCCES;
}

uint8_t i2c_write(uint8_t device_addr, uint8_t reg_addr, const uint8_t* data, uint8_t length) {
    uint8_t status;
    
    status = i2c_start();
    if (status != I2C_SUCCES) {
        i2c_stop();
        return status;
    }
    
    status = i2c_write_internal((device_addr << 1) | 0x00);
    if (status != I2C_SUCCES || TW_STATUS != TW_MT_SLA_ACK) {
        i2c_stop();
        return I2C_ERROR_SLAW;
    }
    
    status = i2c_write_internal(reg_addr);
    if (status != I2C_SUCCES || TW_STATUS != TW_MT_DATA_ACK) {
        i2c_stop();
        return I2C_ERROR_DATA;
    }
    
    for (uint8_t i = 0; i < length; i++) {
        status = i2c_write_internal(data[i]);
        if (status != I2C_SUCCES || TW_STATUS != TW_MT_DATA_ACK) {
            i2c_stop();
            return I2C_ERROR_DATA;
        }
    }
    
    i2c_stop();
    return I2C_SUCCES;
}

uint8_t i2c_read_byte(uint8_t device_addr, uint8_t reg_addr, uint8_t* data) {
    return i2c_read(device_addr, reg_addr, data, 1);
}

uint8_t i2c_read(uint8_t device_addr, uint8_t reg_addr, uint8_t* data, uint8_t length) {
    uint8_t status;
    
    // START + SLA+W to set register address
    status = i2c_start();
    if (status != I2C_SUCCES) {
        i2c_stop();
        return status;
    }
    
    status = i2c_write_internal((device_addr << 1) | 0x00);
    if (status != I2C_SUCCES || TW_STATUS != TW_MT_SLA_ACK) {
        i2c_stop();
        return I2C_ERROR_SLAW;
    }
    
    status = i2c_write_internal(reg_addr);
    if (status != I2C_SUCCES || TW_STATUS != TW_MT_DATA_ACK) {
        i2c_stop();
        return I2C_ERROR_DATA;
    }
    
    // Repeated START + SLA+R to read data
    status = i2c_start();
    if (status != I2C_SUCCES) {
        i2c_stop();
        return status;
    }
    
    status = i2c_write_internal((device_addr << 1) | 0x01);
    if (status != I2C_SUCCES || TW_STATUS != TW_MR_SLA_ACK) {
        i2c_stop();
        return I2C_ERROR_SLAR;
    }
    
    // Read data bytes
    for (uint8_t i = 0; i < length; i++) {
        if (i == length - 1) {
            data[i] = i2c_read_nack();  // Last byte, send NACK
        } else {
            data[i] = i2c_read_ack();   // Send ACK for more data
        }
    }
    
    i2c_stop();
    return I2C_SUCCES;
}

uint8_t i2c_send_byte_raw(uint8_t device_addr, uint8_t data) {
    uint8_t status;
    
    // Send START condition
    status = i2c_start();
    if (status != I2C_SUCCES) {
        return status;
    }
    
    // Send device address with write bit
    status = i2c_write_internal(device_addr << 1);
    if (status != I2C_SUCCES || TW_STATUS != TW_MT_SLA_ACK) {
        i2c_stop();
        return I2C_ERROR_SLAW;
    }
    
    // Send data byte
    status = i2c_write_internal(data);
    if (status != I2C_SUCCES || TW_STATUS != TW_MT_DATA_ACK) {
        i2c_stop();
        return I2C_ERROR_DATA;
    }
    
    // Send STOP condition
    i2c_stop();
    return I2C_SUCCES;
}