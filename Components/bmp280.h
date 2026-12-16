/*
 * bmp280.h
 *
 * Temperature and pressure sensor BMP280. Knows nothing about I2C.
 */

#ifndef BMP280_H_
#define BMP280_H_

#include <stdbool.h>
#include <stdint.h>

typedef bool (*Bmp280Read)(uint8_t registerAddress, uint8_t *data, uint32_t size);

typedef bool (*Bmp280Write)(const uint8_t *data, uint32_t size);

typedef struct {
    int32_t temperature;    // 0.01 degC
    uint32_t pressure;      // Pa
} Bmp280Data;

typedef struct {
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
} Bmp280Calibration;

typedef struct {
    Bmp280Read read;
    Bmp280Write write;
    Bmp280Calibration calibration;
} Bmp280;

// Returns false if the sensor did not answer or is not a BMP280
bool Bmp280_Init(Bmp280 *sensor, Bmp280Read read, Bmp280Write write);

bool Bmp280_StartMeasurement(const Bmp280 *sensor);

// At least 7 ms after Bmp280_StartMeasurement()
bool Bmp280_ReadData(const Bmp280 *sensor, Bmp280Data *data);

#endif /* BMP280_H_ */
