/*
 * weather_service.h - Clock
 *
 * Temperature and pressure from the BMP280, measured once a minute.
 */

#ifndef WEATHER_SERVICE_H_
#define WEATHER_SERVICE_H_

#include <stdbool.h>
#include <stdint.h>
#include "bmp280.h"

// Does not access the sensor: the first update does
void WeatherService_Init(Bmp280Read read, Bmp280Write write);

// Call once a second. Returns false if the sensor did not answer
bool WeatherService_Update(uint32_t nowMs);

// NULL until the first measurement
const Bmp280Data *WeatherService_Latest(void);

#endif /* WEATHER_SERVICE_H_ */
