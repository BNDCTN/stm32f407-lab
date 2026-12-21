/*
 * weather_view.h - Clock
 *
 * Weather values the way the user sees them. Shared by the weather and history pages.
 */

#ifndef WEATHER_VIEW_H_
#define WEATHER_VIEW_H_

#include <stddef.h>
#include <stdint.h>
#include "bmp280.h"
#include "services/settings_service.h"

// 0.1 degC
int32_t WeatherView_Temperature(const Bmp280Data *weather);

// Tenths of the selected unit, at sea level if the altitude is set
int32_t WeatherView_Pressure(const Bmp280Data *weather, const Settings *settings);

const char *WeatherView_PressureUnit(const Settings *settings);

// -123 gives "-12.3"
void WeatherView_FormatTenths(char *text, size_t size, int32_t tenths);

#endif /* WEATHER_VIEW_H_ */
