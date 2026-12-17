/*
 * clock_screen.c - Clock
 */

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "clock_screen.h"
#include "fault.h"

#define CHAR_STEP   6U      // 5 pixels of a character + 1 empty

static void ClockScreen_DrawCentered(Ssd1306 *display, uint8_t y, const char *text);
static const char *ClockScreen_WeekdayName(uint8_t weekday);

bool ClockScreen_Draw(Ssd1306 *display, const Ds3231DateTime *now, const Bmp280Data *weather)
{
    ASSERT(display != NULL);
    ASSERT(now != NULL);

    char date[16];      // "12.12.2026"
    char time[16];      // "21:55:35"

    snprintf(date, sizeof(date), "%02u.%02u.%04u", now->day, now->month, now->year);
    snprintf(time, sizeof(time), "%02u:%02u:%02u", now->hours, now->minutes, now->seconds);

    Ssd1306_Clear(display);

    ClockScreen_DrawCentered(display, 2, date);
    Ssd1306_DrawStringScaled(display, 16, 18, time, 2U);
    ClockScreen_DrawCentered(display, 38, ClockScreen_WeekdayName(now->weekday));

    if (weather != NULL) {
        char text[32];      // "-12.3C 1013.2hPa"
        int32_t tenths = weather->temperature / 10;
        uint32_t absTenths = (uint32_t)(tenths < 0 ? -tenths : tenths);

        snprintf(text, sizeof(text), "%s%lu.%luC %lu.%luhPa",
                 tenths < 0 ? "-" : "", absTenths / 10U, absTenths % 10U,
                 weather->pressure / 100U, weather->pressure % 100U / 10U);
        ClockScreen_DrawCentered(display, 54, text);
    }

    return Ssd1306_Update(display);
}

static void ClockScreen_DrawCentered(Ssd1306 *display, uint8_t y, const char *text)
{
    uint8_t x = (uint8_t)((SSD1306_WIDTH - strlen(text) * CHAR_STEP) / 2U);

    Ssd1306_DrawString(display, x, y, text);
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
