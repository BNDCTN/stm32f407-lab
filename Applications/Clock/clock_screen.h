/*
 * clock_screen.h - Clock
 *
 * The main screen: date, time, weekday and the weather.
 */

#ifndef CLOCK_SCREEN_H_
#define CLOCK_SCREEN_H_

#include <stdbool.h>
#include "bmp280.h"
#include "ds3231.h"
#include "ssd1306.h"

// weather: NULL leaves its line empty. Returns false if the display did not answer
bool ClockScreen_Draw(Ssd1306 *display, const Ds3231DateTime *now, const Bmp280Data *weather);

#endif /* CLOCK_SCREEN_H_ */
