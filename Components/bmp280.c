/*
 * bmp280.c
 */

#include <stddef.h>
#include "bmp280.h"
#include "fault.h"

#define REGISTER_CALIBRATION    0x88U
#define REGISTER_ID             0xD0U
#define REGISTER_CTRL_MEAS      0xF4U
#define REGISTER_PRESSURE       0xF7U

#define CHIP_ID_BMP280          0x58U
#define CHIP_ID_BME280          0x60U   // BME280 is compatible

#define MEASURE_ONCE            0x25U

#define DATA_SIZE               6U

_Static_assert(sizeof(Bmp280Calibration) == 24U, "the struct must match the registers");

static int32_t Bmp280_ToSample(const uint8_t bytes[3]);
static int32_t Bmp280_CompensateTemperature(const Bmp280Calibration *calibration,
                                            int32_t sample, int32_t *fine);
static uint32_t Bmp280_CompensatePressure(const Bmp280Calibration *calibration,
                                          int32_t sample, int32_t fine);

bool Bmp280_Init(Bmp280 *sensor, Bmp280Read read, Bmp280Write write)
{
    ASSERT(sensor != NULL);
    ASSERT(read != NULL);
    ASSERT(write != NULL);

    sensor->read = read;
    sensor->write = write;

    uint8_t id;

    if (!sensor->read(REGISTER_ID, &id, 1U)) {
        return false;
    }

    if (id != CHIP_ID_BMP280 && id != CHIP_ID_BME280) {
        return false;
    }

    return sensor->read(REGISTER_CALIBRATION, (uint8_t *)&sensor->calibration,
                        sizeof(sensor->calibration));
}

bool Bmp280_StartMeasurement(const Bmp280 *sensor)
{
    ASSERT(sensor != NULL);
    ASSERT(sensor->write != NULL);

    const uint8_t command[] = { REGISTER_CTRL_MEAS, MEASURE_ONCE };

    return sensor->write(command, sizeof(command));
}

bool Bmp280_ReadData(const Bmp280 *sensor, Bmp280Data *data)
{
    ASSERT(sensor != NULL);
    ASSERT(sensor->read != NULL);
    ASSERT(data != NULL);

    uint8_t bytes[DATA_SIZE];

    if (!sensor->read(REGISTER_PRESSURE, bytes, sizeof(bytes))) {
        return false;
    }

    int32_t fine;

    data->temperature = Bmp280_CompensateTemperature(&sensor->calibration,
                                                     Bmp280_ToSample(&bytes[3]), &fine);
    data->pressure = Bmp280_CompensatePressure(&sensor->calibration,
                                               Bmp280_ToSample(&bytes[0]), fine);

    return true;
}

static int32_t Bmp280_ToSample(const uint8_t bytes[3])
{
    return (int32_t)((uint32_t)bytes[0] << 12 | (uint32_t)bytes[1] << 4 | bytes[2] >> 4);
}

// Compensation formulas from the datasheet, section 8.2

static int32_t Bmp280_CompensateTemperature(const Bmp280Calibration *calibration,
                                            int32_t sample, int32_t *fine)
{
    int32_t t1 = calibration->dig_T1;
    int32_t var1 = (((sample >> 3) - (t1 << 1)) * calibration->dig_T2) >> 11;
    int32_t var2 = (((((sample >> 4) - t1) * ((sample >> 4) - t1)) >> 12)
                    * calibration->dig_T3) >> 14;

    *fine = var1 + var2;

    return (*fine * 5 + 128) >> 8;
}

static uint32_t Bmp280_CompensatePressure(const Bmp280Calibration *calibration,
                                          int32_t sample, int32_t fine)
{
    int64_t var1 = (int64_t)fine - 128000;
    int64_t var2 = var1 * var1 * calibration->dig_P6;

    var2 = var2 + var1 * calibration->dig_P5 * (1LL << 17);
    var2 = var2 + (int64_t)calibration->dig_P4 * (1LL << 35);

    var1 = ((var1 * var1 * calibration->dig_P3) >> 8)
           + var1 * calibration->dig_P2 * (1LL << 12);
    var1 = (((1LL << 47) + var1) * calibration->dig_P1) >> 33;

    if (var1 == 0) {
        return 0U;
    }

    int64_t p = 1048576 - sample;

    p = ((p * (1LL << 31) - var2) * 3125) / var1;
    var1 = ((int64_t)calibration->dig_P9 * (p >> 13) * (p >> 13)) >> 25;
    var2 = ((int64_t)calibration->dig_P8 * p) >> 19;
    p = ((p + var1 + var2) >> 8) + (int64_t)calibration->dig_P7 * (1LL << 4);

    return (uint32_t)(p >> 8);      // Pa * 256 -> Pa
}
