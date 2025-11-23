/**
 * @file bme280.c
 * @brief BME280 temperature, humidity, and pressure sensor driver implementation
 */

#include "drivers/bme280.h"
#include "drivers/i2c.h"
#include <util/delay.h>

// BME280 register addresses
#define BME280_REG_ID           0xD0
#define BME280_REG_RESET        0xE0
#define BME280_REG_CTRL_HUM     0xF2
#define BME280_REG_STATUS       0xF3
#define BME280_REG_CTRL_MEAS    0xF4
#define BME280_REG_CONFIG       0xF5
#define BME280_REG_PRESS_MSB    0xF7
#define BME280_REG_TEMP_MSB     0xFA
#define BME280_REG_HUM_MSB      0xFD

// BME280 calibration data registers
#define BME280_REG_CALIB_00     0x88
#define BME280_REG_CALIB_26     0xE1

// BME280 chip ID
#define BME280_CHIP_ID          0x60

// BME280 commands
#define BME280_SOFT_RESET       0xB6

// BME280 configuration values
#define BME280_MODE_NORMAL      0x03
#define BME280_MODE_FORCED      0x01
#define BME280_OVERSAMPLING_1X  0x01
#define BME280_OVERSAMPLING_2X  0x02
#define BME280_OVERSAMPLING_16X 0x05

// Calibration data
static struct {
    uint16_t dig_T1;
    int16_t dig_T2;
    int16_t dig_T3;
    uint16_t dig_P1;
    int16_t dig_P2;
    int16_t dig_P3;
    int16_t dig_P4;
    int16_t dig_P5;
    int16_t dig_P6;
    int16_t dig_P7;
    int16_t dig_P8;
    int16_t dig_P9;
    uint8_t dig_H1;
    int16_t dig_H2;
    uint8_t dig_H3;
    int16_t dig_H4;
    int16_t dig_H5;
    int8_t dig_H6;
} calib_data;

static int32_t t_fine;  // Temperature compensation value

// Helper function to read calibration data
static uint8_t bme280_read_calibration_data(void) {
    uint8_t calib[26];
    uint8_t calib_hum[7];
    
    // Read temperature and pressure calibration data (0x88-0xA1)
    if (i2c_read_bytes(BME280_I2C_ADDRESS, BME280_REG_CALIB_00, calib, 26) != 0) {
        return BME280_ERROR;
    }
    
    // Read humidity calibration data (0xE1-0xE7)
    if (i2c_read_bytes(BME280_I2C_ADDRESS, BME280_REG_CALIB_26, calib_hum, 7) != 0) {
        return BME280_ERROR;
    }
    
    // Parse calibration data
    calib_data.dig_T1 = (calib[1] << 8) | calib[0];
    calib_data.dig_T2 = (calib[3] << 8) | calib[2];
    calib_data.dig_T3 = (calib[5] << 8) | calib[4];
    
    calib_data.dig_P1 = (calib[7] << 8) | calib[6];
    calib_data.dig_P2 = (calib[9] << 8) | calib[8];
    calib_data.dig_P3 = (calib[11] << 8) | calib[10];
    calib_data.dig_P4 = (calib[13] << 8) | calib[12];
    calib_data.dig_P5 = (calib[15] << 8) | calib[14];
    calib_data.dig_P6 = (calib[17] << 8) | calib[16];
    calib_data.dig_P7 = (calib[19] << 8) | calib[18];
    calib_data.dig_P8 = (calib[21] << 8) | calib[20];
    calib_data.dig_P9 = (calib[23] << 8) | calib[22];
    
    calib_data.dig_H1 = calib[25];
    calib_data.dig_H2 = (calib_hum[1] << 8) | calib_hum[0];
    calib_data.dig_H3 = calib_hum[2];
    calib_data.dig_H4 = (calib_hum[3] << 4) | (calib_hum[4] & 0x0F);
    calib_data.dig_H5 = (calib_hum[5] << 4) | ((calib_hum[4] >> 4) & 0x0F);
    calib_data.dig_H6 = calib_hum[6];
    
    return BME280_OK;
}

// Compensate temperature reading
static int32_t compensate_temperature(int32_t adc_T) {
    int32_t var1, var2, T;
    
    var1 = ((((adc_T >> 3) - ((int32_t)calib_data.dig_T1 << 1))) * ((int32_t)calib_data.dig_T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((int32_t)calib_data.dig_T1)) * ((adc_T >> 4) - ((int32_t)calib_data.dig_T1))) >> 12) * ((int32_t)calib_data.dig_T3)) >> 14;
    
    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;
    
    return T;
}

// Compensate pressure reading
static uint32_t compensate_pressure(int32_t adc_P) {
    int64_t var1, var2, p;
    
    var1 = ((int64_t)t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)calib_data.dig_P6;
    var2 = var2 + ((var1 * (int64_t)calib_data.dig_P5) << 17);
    var2 = var2 + (((int64_t)calib_data.dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)calib_data.dig_P3) >> 8) + ((var1 * (int64_t)calib_data.dig_P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)calib_data.dig_P1) >> 33;
    
    if (var1 == 0) {
        return 0;
    }
    
    p = 1048576 - adc_P;
    p = (((p << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)calib_data.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)calib_data.dig_P8) * p) >> 19;
    p = ((p + var1 + var2) >> 8) + (((int64_t)calib_data.dig_P7) << 4);
    
    return (uint32_t)(p >> 8);
}

// Compensate humidity reading
static uint32_t compensate_humidity(int32_t adc_H) {
    int32_t v_x1_u32r;
    
    v_x1_u32r = (t_fine - ((int32_t)76800));
    v_x1_u32r = (((((adc_H << 14) - (((int32_t)calib_data.dig_H4) << 20) - (((int32_t)calib_data.dig_H5) * v_x1_u32r)) +
                   ((int32_t)16384)) >> 15) * (((((((v_x1_u32r * ((int32_t)calib_data.dig_H6)) >> 10) *
                   (((v_x1_u32r * ((int32_t)calib_data.dig_H3)) >> 11) + ((int32_t)32768))) >> 10) + ((int32_t)2097152)) *
                   ((int32_t)calib_data.dig_H2) + 8192) >> 14));
    v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) * ((int32_t)calib_data.dig_H1)) >> 4));
    v_x1_u32r = (v_x1_u32r < 0 ? 0 : v_x1_u32r);
    v_x1_u32r = (v_x1_u32r > 419430400 ? 419430400 : v_x1_u32r);
    
    return (uint32_t)((v_x1_u32r >> 12) * 100) >> 10;
}

uint8_t bme280_init(void) {
    uint8_t chip_id;
    
    // Read chip ID to verify device
    if (i2c_read_byte(BME280_I2C_ADDRESS, BME280_REG_ID, &chip_id) != 0) {
        return BME280_ERROR;
    }
    
    if (chip_id != BME280_CHIP_ID) {
        return BME280_ERROR;
    }
    
    // Soft reset
    if (i2c_write_byte(BME280_I2C_ADDRESS, BME280_REG_RESET, BME280_SOFT_RESET) != 0) {
        return BME280_ERROR;
    }
    
    _delay_ms(10);  // Wait for reset to complete
    
    // Read calibration data
    if (bme280_read_calibration_data() != BME280_OK) {
        return BME280_ERROR;
    }
    
    // Configure humidity oversampling (must be done before ctrl_meas)
    if (i2c_write_byte(BME280_I2C_ADDRESS, BME280_REG_CTRL_HUM, BME280_OVERSAMPLING_1X) != 0) {
        return BME280_ERROR;
    }
    
    // Configure temperature and pressure oversampling, and set to normal mode
    uint8_t ctrl_meas = (BME280_OVERSAMPLING_1X << 5) |  // Temperature oversampling
                        (BME280_OVERSAMPLING_1X << 2) |  // Pressure oversampling
                        BME280_MODE_NORMAL;               // Normal mode
    
    if (i2c_write_byte(BME280_I2C_ADDRESS, BME280_REG_CTRL_MEAS, ctrl_meas) != 0) {
        return BME280_ERROR;
    }
    
    // Configure standby time and filter (not critical, using defaults)
    if (i2c_write_byte(BME280_I2C_ADDRESS, BME280_REG_CONFIG, 0x00) != 0) {
        return BME280_ERROR;
    }
    
    _delay_ms(100);  // Wait for first measurement
    
    return BME280_OK;
}

uint8_t bme280_read_data(bme280_data_t* data) {
    uint8_t raw_data[8];
    int32_t adc_T, adc_P, adc_H;
    
    // Read all measurement registers (0xF7-0xFE)
    if (i2c_read_bytes(BME280_I2C_ADDRESS, BME280_REG_PRESS_MSB, raw_data, 8) != 0) {
        return BME280_ERROR;
    }
    
    // Parse raw ADC values
    adc_P = ((uint32_t)raw_data[0] << 12) | ((uint32_t)raw_data[1] << 4) | ((uint32_t)raw_data[2] >> 4);
    adc_T = ((uint32_t)raw_data[3] << 12) | ((uint32_t)raw_data[4] << 4) | ((uint32_t)raw_data[5] >> 4);
    adc_H = ((uint32_t)raw_data[6] << 8) | (uint32_t)raw_data[7];
    
    // Compensate temperature (must be done first)
    data->temperature_celsius = compensate_temperature(adc_T);
    
    // Compensate pressure (uses t_fine from temperature compensation)
    data->pressure_pa = compensate_pressure(adc_P);
    
    // Compensate humidity (uses t_fine from temperature compensation)
    data->humidity_percent = compensate_humidity(adc_H);
    
    return BME280_OK;
}
