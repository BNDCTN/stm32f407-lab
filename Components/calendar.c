/*
 * calendar.c
 */

#include <stdbool.h>
#include "calendar.h"
#include "fault.h"

#define FIRST_YEAR 2000U
#define LAST_YEAR  2099U

static bool Calendar_IsLeapYear(uint16_t year);

uint8_t Calendar_DaysInMonth(uint16_t year, uint8_t month)
{
    static const uint8_t days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    ASSERT(year >= FIRST_YEAR && year <= LAST_YEAR);
    ASSERT(month >= 1U && month <= 12U);

    if (month == 2U && Calendar_IsLeapYear(year)) {
        return 29U;
    }

    return days[month - 1U];
}

uint32_t Calendar_DaysSince2000(uint16_t year, uint8_t month, uint8_t day)
{
    ASSERT(day >= 1U && day <= Calendar_DaysInMonth(year, month));

    uint32_t days = day - 1U;

    for (uint16_t y = FIRST_YEAR; y < year; y++) {
        days += Calendar_IsLeapYear(y) ? 366U : 365U;
    }
    for (uint8_t m = 1U; m < month; m++) {
        days += Calendar_DaysInMonth(year, m);
    }

    return days;
}

uint8_t Calendar_Weekday(uint16_t year, uint8_t month, uint8_t day)
{
    uint32_t days = Calendar_DaysSince2000(year, month, day);

    return (uint8_t)((days + 5U) % 7U + 1U);       // 01.01.2000 is a Saturday
}

// Enough for 2000..2099: 2000 is a leap year
static bool Calendar_IsLeapYear(uint16_t year)
{
    return year % 4U == 0U;
}
