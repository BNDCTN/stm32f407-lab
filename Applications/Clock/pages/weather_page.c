/*
 * weather_page.c - Clock
 */

#include <stddef.h>
#include <stdio.h>
#include "weather_page.h"
#include "weather_settings_page.h"
#include "font5x7.h"
#include "fault.h"
#include "services/history_service.h"
#include "services/settings_service.h"
#include "services/weather_service.h"
#include "views/weather_view.h"

typedef struct {
    char temperature[24];
    char pressure[24];
} WeatherText;

static void WeatherPage_Draw(Canvas *canvas);
static void WeatherPage_Select(void);
static WeatherText WeatherPage_Format(const Bmp280Data *weather, const Settings *settings);
static const char *WeatherPage_TrendSymbol(PressureTrend trend);

const Page weatherPage = {
    .draw = WeatherPage_Draw,
    .primaryAction = WeatherPage_Select,
    .secondaryAction = WeatherSettingsPage_Open
};

static bool pressureFirst = false;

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

    // An extreme altitude setting can make the pressure too wide for big digits
    uint8_t scale = Canvas_StringWidth(primary, 2U) <= CANVAS_WIDTH ? 2U : 1U;

    Canvas_DrawStringCentered(canvas, 24, primary, scale);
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
    char number[16];

    WeatherView_FormatTenths(number, sizeof(number), WeatherView_Temperature(weather));
    snprintf(text.temperature, sizeof(text.temperature), "%s" FONT5X7_DEGREE "C", number);

    WeatherView_FormatTenths(number, sizeof(number), WeatherView_Pressure(weather, settings));
    snprintf(text.pressure, sizeof(text.pressure), "%s%s%s", number,
             WeatherView_PressureUnit(settings),
             WeatherPage_TrendSymbol(HistoryService_PressureTrend()));

    return text;
}

static const char *WeatherPage_TrendSymbol(PressureTrend trend)
{
    switch (trend) {
    case PRESSURE_TREND_RISING:
        return FONT5X7_ARROW_UP;
    case PRESSURE_TREND_FALLING:
        return FONT5X7_ARROW_DOWN;
    case PRESSURE_TREND_STEADY:
        return FONT5X7_ARROW_RIGHT;
    case PRESSURE_TREND_UNKNOWN:
    default:
        return "";
    }
}
