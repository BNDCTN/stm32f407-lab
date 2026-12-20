/*
 * clock_view.c - Clock
 */

#include <stddef.h>
#include <stdio.h>
#include "clock_view.h"
#include "fault.h"

typedef struct {
    char date[16];      // "12.12.2026"
    char time[16];      // "21:55:35"
} ClockText;

typedef struct {
    uint8_t x;
    uint8_t y;
    uint8_t width;
    uint8_t height;
} FieldRect;

// Must match the positions in ClockView_Draw
static const FieldRect fieldRects[CLOCK_FIELD_COUNT] = {
    [CLOCK_FIELD_HOURS]   = { 14, 20, 28, 22 },
    [CLOCK_FIELD_MINUTES] = { 49, 20, 28, 22 },
    [CLOCK_FIELD_DAY]     = { 32,  2, 14, 12 },
    [CLOCK_FIELD_MONTH]   = { 50,  2, 14, 12 },
    [CLOCK_FIELD_YEAR]    = { 68,  2, 28, 12 },
};

static ClockText ClockView_Format(const Ds3231DateTime *dateTime);
static const char *ClockView_WeekdayName(uint8_t weekday);

void ClockView_Draw(Canvas *canvas, const Ds3231DateTime *dateTime)
{
    ASSERT(canvas != NULL);
    ASSERT(dateTime != NULL);

    ClockText text = ClockView_Format(dateTime);

    Canvas_DrawStringCentered(canvas, 4, text.date, 1U);
    Canvas_DrawStringCentered(canvas, 24, text.time, 2U);
    Canvas_DrawStringCentered(canvas, 50, ClockView_WeekdayName(dateTime->weekday), 1U);
}

void ClockView_Highlight(Canvas *canvas, ClockField field)
{
    ASSERT(canvas != NULL);
    ASSERT(field < CLOCK_FIELD_COUNT);

    const FieldRect *rect = &fieldRects[field];

    Canvas_InvertRect(canvas, rect->x, rect->y, rect->width, rect->height);
}

static ClockText ClockView_Format(const Ds3231DateTime *dateTime)
{
    ClockText text;

    snprintf(text.date, sizeof(text.date), "%02u.%02u.%04u",
             dateTime->day, dateTime->month, dateTime->year);

    snprintf(text.time, sizeof(text.time), "%02u:%02u:%02u",
             dateTime->hours, dateTime->minutes, dateTime->seconds);

    return text;
}

// The DS3231 only counts 1..7. Here 1 is Monday: the clock must be set the same way
static const char *ClockView_WeekdayName(uint8_t weekday)
{
    static const char *const names[] = {
        "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday",
    };

    if (weekday < 1U || weekday > 7U) {
        return "?";
    }

    return names[weekday - 1U];
}
