/*
 * clock_screen.c - Clock
 */

#include <stddef.h>
#include <stdio.h>
#include "clock_screen.h"
#include "fault.h"

static void ClockScreen_DrawCentered(Canvas *canvas, uint8_t y, const char *text, uint8_t scale);
static const char *ClockScreen_WeekdayName(uint8_t weekday);

void ClockScreen_Draw(Canvas *canvas, const Ds3231DateTime *now, const Bmp280Data *weather)
{
    ASSERT(canvas != NULL);
    ASSERT(now != NULL);

    char date[16];      // "12.12.2026"
    char time[16];      // "21:55:35"

    snprintf(date, sizeof(date), "%02u.%02u.%04u", now->day, now->month, now->year);
    snprintf(time, sizeof(time), "%02u:%02u:%02u", now->hours, now->minutes, now->seconds);

    ClockScreen_DrawCentered(canvas, 2, date, 1U);
    ClockScreen_DrawCentered(canvas, 18, time, 2U);
    ClockScreen_DrawCentered(canvas, 38, ClockScreen_WeekdayName(now->weekday), 1U);

    if (weather != NULL) {
        char text[32];      // "-12.3C 1013.2hPa"
        int32_t tenths = weather->temperature / 10;
        uint32_t absTenths = (uint32_t)(tenths < 0 ? -tenths : tenths);

        snprintf(text, sizeof(text), "%s%lu.%luC %lu.%luhPa",
                 tenths < 0 ? "-" : "", absTenths / 10U, absTenths % 10U,
                 weather->pressure / 100U, weather->pressure % 100U / 10U);
        ClockScreen_DrawCentered(canvas, 54, text, 1U);
    }
}

static void ClockScreen_DrawCentered(Canvas *canvas, uint8_t y, const char *text, uint8_t scale)
{
    uint32_t width = Canvas_StringWidth(text, scale);

    ASSERT(width <= CANVAS_WIDTH);
    uint8_t x = (uint8_t)((CANVAS_WIDTH - width) / 2U);

    Canvas_DrawStringScaled(canvas, x, y, text, scale);
}

// The DS3231 only counts 1..7. Here 1 is Monday: the clock must be set the same way
static const char *ClockScreen_WeekdayName(uint8_t weekday)
{
    static const char *const names[] = {
        "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday",
    };

    if (weekday < 1U || weekday > 7U) {
        return "?";
    }

    return names[weekday - 1U];
}
