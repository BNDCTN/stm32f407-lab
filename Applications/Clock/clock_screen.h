/*
 * clock_screen.h - Clock
 *
 * The main screen: date, time, weekday and the weather.
 */

#ifndef CLOCK_SCREEN_H_
#define CLOCK_SCREEN_H_

#include "bmp280.h"
#include "ds3231.h"
#include "canvas.h"

// weather: NULL until the first measurement, its line stays empty
void ClockScreen_Draw(Canvas *canvas, const Ds3231DateTime *now, const Bmp280Data *weather);

#endif /* CLOCK_SCREEN_H_ */
