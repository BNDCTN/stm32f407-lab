/*
 * weather_service.c - Clock
 */

#include <stddef.h>
#include "weather_service.h"
#include "fault.h"

#define PERIOD_S        60U
#define MEASURE_MS      7U      // longest measurement time, datasheet

_Static_assert(PERIOD_S >= 2U, "a measurement takes two seconds: start and read");

typedef enum {
    STATE_WAITING,
    STATE_MEASURING,
} State;

static Bmp280Read sensorRead;
static Bmp280Write sensorWrite;
static Bmp280 sensor;
static bool sensorReady = false;

static Bmp280Data latest;
static bool hasData = false;

static State state = STATE_WAITING;
static uint32_t secondsLeft = 0U;
static uint32_t startMs;

static bool WeatherService_Start(uint32_t nowMs);
static bool WeatherService_Finish(uint32_t nowMs);

void WeatherService_Init(Bmp280Read read, Bmp280Write write)
{
    ASSERT(read != NULL);
    ASSERT(write != NULL);

    sensorRead = read;
    sensorWrite = write;
}

bool WeatherService_Update(uint32_t nowMs)
{
    ASSERT(sensorRead != NULL);     // WeatherService_Init() was not called

    switch (state) {
    case STATE_WAITING:
        if (secondsLeft > 0U) {
            secondsLeft--;
            return true;
        }

        return WeatherService_Start(nowMs);

    case STATE_MEASURING:
    default:
        return WeatherService_Finish(nowMs);
    }
}

const Bmp280Data *WeatherService_Latest(void)
{
    return hasData ? &latest : NULL;
}

// The init is retried here: the sensor may be connected later
static bool WeatherService_Start(uint32_t nowMs)
{
    if (!sensorReady) {
        sensorReady = Bmp280_Init(&sensor, sensorRead, sensorWrite);

        if (!sensorReady) {
            hasData = false;
            return false;
        }
    }

    if (!Bmp280_StartMeasurement(&sensor)) {
        hasData = false;
        return false;
    }

    startMs = nowMs;
    secondsLeft = PERIOD_S - 2U;
    state = STATE_MEASURING;
    return true;
}

static bool WeatherService_Finish(uint32_t nowMs)
{
    if (nowMs - startMs < MEASURE_MS) {
        return true;
    }

    state = STATE_WAITING;

    if (!Bmp280_ReadData(&sensor, &latest)) {
        secondsLeft = 0U;
        hasData = false;
        return false;
    }

    hasData = true;
    return true;
}
