/*
 * history_service.c - Clock
 */

#include <stddef.h>
#include "history_service.h"
#include "fault.h"

#define PERIOD_MINUTES      (60U / HISTORY_SAMPLES_PER_HOUR)
#define NO_PERIOD           UINT32_MAX

#define TREND_AGE           (3U * HISTORY_SAMPLES_PER_HOUR)
#define TREND_STEADY_PA     100     // 1 hPa, less is noise and slow drift

_Static_assert(60U % HISTORY_SAMPLES_PER_HOUR == 0U, "a period must be whole minutes");
_Static_assert(TREND_AGE < HISTORY_SIZE, "the trend needs a sample 3 hours old");

static Bmp280Data samples[HISTORY_SIZE];
static uint32_t next = 0U;      // where the next sample goes
static uint32_t count = 0U;
static uint32_t lastPeriod = NO_PERIOD;

void HistoryService_Update(const Ds3231DateTime *now, const Bmp280Data *weather)
{
    if (now == NULL || weather == NULL) {
        return;
    }

    uint32_t period = (now->hours * 60U + now->minutes) / PERIOD_MINUTES;

    if (period == lastPeriod) {
        return;
    }

    lastPeriod = period;
    samples[next] = *weather;
    next = (next + 1U) % HISTORY_SIZE;

    if (count < HISTORY_SIZE) {
        count++;
    }
}

uint32_t HistoryService_Count(void)
{
    return count;
}

const Bmp280Data *HistoryService_Get(uint32_t age)
{
    ASSERT(age < count);

    return &samples[(next + HISTORY_SIZE - 1U - age) % HISTORY_SIZE];
}

PressureTrend HistoryService_PressureTrend(void)
{
    if (count <= TREND_AGE) {
        return PRESSURE_TREND_UNKNOWN;
    }

    int32_t change = (int32_t)HistoryService_Get(0U)->pressure
                     - (int32_t)HistoryService_Get(TREND_AGE)->pressure;

    if (change >= TREND_STEADY_PA) {
        return PRESSURE_TREND_RISING;
    }

    if (change <= -TREND_STEADY_PA) {
        return PRESSURE_TREND_FALLING;
    }

    return PRESSURE_TREND_STEADY;
}
