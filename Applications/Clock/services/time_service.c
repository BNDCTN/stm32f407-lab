/*
 * time_service.c - Clock
 */

#include <stddef.h>
#include "time_service.h"

static Ds3231 rtc;
static Ds3231DateTime now;
static bool hasTime = false;

static bool TimeService_SetTimeIfLost(void);

bool TimeService_Init(Ds3231Read read, Ds3231Write write)
{
    Ds3231_Init(&rtc, read, write);

    // Both are tried: the time may be lost while the square wave still works
    bool timeSet = TimeService_SetTimeIfLost();
    bool squareWave = Ds3231_EnableSquareWave(&rtc);

    return timeSet && squareWave;
}

bool TimeService_Update(void)
{
    if (!Ds3231_ReadDateTime(&rtc, &now)) {
        return false;
    }

    hasTime = true;
    return true;
}

bool TimeService_Set(Ds3231DateTime dateTime)
{
    if (!Ds3231_SetDateTime(&rtc, &dateTime)) {
        return false;
    }

    now = dateTime;
    hasTime = true;
    return true;
}

const Ds3231DateTime *TimeService_Now(void)
{
    return hasTime ? &now : NULL;
}

static bool TimeService_SetTimeIfLost(void)
{
    static const Ds3231DateTime initialTime = {
        .day = 14,
        .month = 12,
        .year = 2026,
        .weekday = 1,
        .hours = 12,
        .minutes = 45,
        .seconds = 0
    };

    bool lost;

    if (!Ds3231_IsTimeLost(&rtc, &lost)) {
        return false;
    }

    return !lost || Ds3231_SetDateTime(&rtc, &initialTime);
}
