/*
 * weather_view.c - Clock
 */

#include <math.h>
#include <stdio.h>
#include "weather_view.h"
#include "fault.h"

#define PA_PER_10000_MMHG_TENTHS    133322U     // 0.1 mmHg is 13.3322 Pa

static uint32_t WeatherView_ToSeaLevel(uint32_t pressure, uint16_t altitude);

int32_t WeatherView_Temperature(const Bmp280Data *weather)
{
    ASSERT(weather != NULL);

    return weather->temperature / 10;
}

int32_t WeatherView_Pressure(const Bmp280Data *weather, const Settings *settings)
{
    ASSERT(weather != NULL);
    ASSERT(settings != NULL);

    uint32_t pressure = WeatherView_ToSeaLevel(weather->pressure, settings->altitude);

    if (settings->pressureUnit == PRESSURE_UNIT_MMHG) {
        return (int32_t)(pressure * 10000U / PA_PER_10000_MMHG_TENTHS);
    }

    return (int32_t)(pressure / 10U);
}

const char *WeatherView_PressureUnit(const Settings *settings)
{
    ASSERT(settings != NULL);

    return settings->pressureUnit == PRESSURE_UNIT_MMHG ? "mmHg" : "hPa";
}

void WeatherView_FormatTenths(char *text, size_t size, int32_t tenths)
{
    ASSERT(text != NULL);

    uint32_t absTenths = (uint32_t)(tenths < 0 ? -tenths : tenths);

    snprintf(text, size, "%s%lu.%lu", tenths < 0 ? "-" : "", absTenths / 10U, absTenths % 10U);
}

// International barometric formula. Forecasts give the pressure at sea level
static uint32_t WeatherView_ToSeaLevel(uint32_t pressure, uint16_t altitude)
{
    return (uint32_t)((float)pressure / powf(1.0f - (float)altitude / 44330.0f, 5.255f));
}
