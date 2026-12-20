/*
 * weather_page.c - Clock
 */

#include <stddef.h>
#include <stdio.h>
#include "weather_page.h"
#include "font5x7.h"
#include "fault.h"
#include "services/weather_service.h"

typedef struct {
    char temperature[16];
    char pressure[16];
} WeatherText;

static void WeatherPage_Draw(Canvas *canvas);
static void WeatherPage_Select(void);
static WeatherText WeatherPage_Format(const Bmp280Data *weather);

const Page weatherPage = {
    .draw = WeatherPage_Draw,
    .primaryAction = WeatherPage_Select,
    .secondaryAction = NULL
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

    WeatherText text = WeatherPage_Format(weather);
    const char *primary = pressureFirst ? text.pressure : text.temperature;
    const char *secondary = pressureFirst ? text.temperature : text.pressure;

    Canvas_DrawStringCentered(canvas, 24, primary, 2U);
    Canvas_DrawStringCentered(canvas, 50, secondary, 1U);
}

static void WeatherPage_Select(void)
{
    pressureFirst = !pressureFirst;
}

static WeatherText WeatherPage_Format(const Bmp280Data *weather)
{
    ASSERT(weather != NULL);

    WeatherText text;
    int32_t tenths = weather->temperature / 10;
    uint32_t absTenths = (uint32_t)(tenths < 0 ? -tenths : tenths);

    snprintf(text.temperature, sizeof(text.temperature), "%s%lu.%lu" FONT5X7_DEGREE "C",
             tenths < 0 ? "-" : "", absTenths / 10U, absTenths % 10U);

    snprintf(text.pressure, sizeof(text.pressure), "%lu.%luhPa",
             weather->pressure / 100U, weather->pressure % 100U / 10U);

    return text;
}
