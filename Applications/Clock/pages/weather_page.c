/*
 * weather_page.c - Clock
 */

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include "weather_page.h"
#include "weather_settings_page.h"
#include "font5x7.h"
#include "fault.h"
#include "services/settings_service.h"
#include "services/weather_service.h"

#define PA_PER_10000_MMHG_TENTHS    133322U     // 0.1 mmHg is 13.3322 Pa

typedef struct {
    char temperature[16];
    char pressure[16];
} WeatherText;

static void WeatherPage_Draw(Canvas *canvas);
static void WeatherPage_Select(void);
static WeatherText WeatherPage_Format(const Bmp280Data *weather, const Settings *settings);
static uint32_t WeatherPage_ToSeaLevel(uint32_t pressure, uint16_t altitude);

const Page weatherPage = {
    .draw = WeatherPage_Draw,
    .primaryAction = WeatherPage_Select,
    .secondaryAction = WeatherSettingsPage_Open
};

static bool pressureFirst = true;

static void WeatherPage_Draw(Canvas *canvas)
{
    ASSERT(canvas != NULL);

    const Bmp280Data *weather = WeatherService_Latest();

    Canvas_DrawStringCentered(canvas, 4, pressureFirst ? "PRESSURE" : "TEMPERATURE", 1U);

    if (weather == NULL) {
        Canvas_DrawStringCentered(canvas, 24, "--.---", 2U);
        Canvas_DrawStringCentered(canvas, 50, "---.----", 1U);
        return;
    }

    WeatherText text = WeatherPage_Format(weather, SettingsService_Get());
    const char *primary = pressureFirst ? text.pressure : text.temperature;
    const char *secondary = pressureFirst ? text.temperature : text.pressure;

    Canvas_DrawStringCentered(canvas, 24, primary, 2U);
    Canvas_DrawStringCentered(canvas, 50, secondary, 1U);
}

static void WeatherPage_Select(void)
{
    pressureFirst = !pressureFirst;
}

static WeatherText WeatherPage_Format(const Bmp280Data *weather, const Settings *settings)
{
    ASSERT(weather != NULL);
    ASSERT(settings != NULL);

    WeatherText text;
    int32_t tenths = weather->temperature / 10;
    uint32_t absTenths = (uint32_t)(tenths < 0 ? -tenths : tenths);

    snprintf(text.temperature, sizeof(text.temperature), "%s%lu.%lu" FONT5X7_DEGREE "C",
             tenths < 0 ? "-" : "", absTenths / 10U, absTenths % 10U);

    bool mmHg = settings->pressureUnit == PRESSURE_UNIT_MMHG;
    uint32_t pressure = WeatherPage_ToSeaLevel(weather->pressure, settings->altitude);
    uint32_t pressureTenths = mmHg ? pressure * 10000U / PA_PER_10000_MMHG_TENTHS
                                   : pressure / 10U;

    snprintf(text.pressure, sizeof(text.pressure), "%lu.%lu%s",
             pressureTenths / 10U, pressureTenths % 10U, mmHg ? "mmHg" : "hPa");

    return text;
}

// International barometric formula. Forecasts give the pressure at sea level
static uint32_t WeatherPage_ToSeaLevel(uint32_t pressure, uint16_t altitude)
{
    return (uint32_t)((float)pressure / powf(1.0f - (float)altitude / 44330.0f, 5.255f));
}
