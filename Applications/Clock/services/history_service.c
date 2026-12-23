/*
 * history_service.c - Clock
 */

#include <stddef.h>
#include "history_service.h"
#include "calendar.h"
#include "fault.h"
#include "storage_map.h"

#define PERIOD_MINUTES      (60U / HISTORY_SAMPLES_PER_HOUR)
#define PERIODS_PER_DAY     (24U * HISTORY_SAMPLES_PER_HOUR)
#define NO_PERIOD           UINT32_MAX

#define TREND_AGE           (3U * HISTORY_SAMPLES_PER_HOUR)
#define TREND_STEADY_PA     100     // 1 hPa, less is noise and slow drift

#define PRESSURE_STEP_PA    2U

// A sample has a fixed slot: period % HISTORY_SIZE, in RAM and in the EEPROM
typedef struct {
    uint32_t period;
    Bmp280Data weather;
} Sample;

typedef struct {
    uint32_t period;
    int16_t temperature;
    uint16_t pressure;
} StoredSample;

_Static_assert(60U % HISTORY_SAMPLES_PER_HOUR == 0U, "a period must be whole minutes");
_Static_assert(TREND_AGE < HISTORY_SIZE, "the trend needs a sample 3 hours old");
_Static_assert(sizeof(StoredSample) == 8U, "no padding in the EEPROM");
_Static_assert(AT24C32_PAGE_SIZE % sizeof(StoredSample) == 0U, "a sample must not cross a page");
_Static_assert(HISTORY_SIZE * sizeof(StoredSample) <= STORAGE_HISTORY_SIZE,
               "the history must fit in its area");

static Sample samples[HISTORY_SIZE];
static uint32_t currentPeriod = NO_PERIOD;
static At24c32 *eeprom = NULL;

static uint32_t HistoryService_Period(const Ds3231DateTime *now);
static bool HistoryService_Save(uint32_t slot);
static uint16_t HistoryService_Address(uint32_t slot);

bool HistoryService_Init(At24c32 *storage)
{
    ASSERT(storage != NULL);

    eeprom = storage;

    for (uint32_t slot = 0U; slot < HISTORY_SIZE; slot++) {
        samples[slot].period = NO_PERIOD;
    }

    for (uint32_t slot = 0U; slot < HISTORY_SIZE; slot++) {
        StoredSample stored;

        if (!At24c32_Read(eeprom, HistoryService_Address(slot),
                          (uint8_t *)&stored, sizeof(stored))) {
            return false;
        }

        if (stored.period != NO_PERIOD && stored.period % HISTORY_SIZE == slot) {
            samples[slot].period = stored.period;
            samples[slot].weather.temperature = stored.temperature;
            samples[slot].weather.pressure = stored.pressure * PRESSURE_STEP_PA;
        }
    }

    return true;
}

bool HistoryService_Update(const Ds3231DateTime *now, const Bmp280Data *weather)
{
    if (now == NULL) {
        return true;
    }

    currentPeriod = HistoryService_Period(now);

    uint32_t slot = currentPeriod % HISTORY_SIZE;

    if (weather == NULL || samples[slot].period == currentPeriod) {
        return true;
    }

    samples[slot].period = currentPeriod;
    samples[slot].weather = *weather;

    return HistoryService_Save(slot);
}

const Bmp280Data *HistoryService_Get(uint32_t age)
{
    ASSERT(age < HISTORY_SIZE);

    if (currentPeriod == NO_PERIOD) {
        return NULL;
    }

    uint32_t period = currentPeriod - age;
    const Sample *sample = &samples[period % HISTORY_SIZE];

    return sample->period == period ? &sample->weather : NULL;
}

PressureTrend HistoryService_PressureTrend(void)
{
    const Bmp280Data *now = HistoryService_Get(0U);
    const Bmp280Data *before = HistoryService_Get(TREND_AGE);

    if (now == NULL || before == NULL) {
        return PRESSURE_TREND_UNKNOWN;
    }

    int32_t change = (int32_t)now->pressure - (int32_t)before->pressure;

    if (change >= TREND_STEADY_PA) {
        return PRESSURE_TREND_RISING;
    }

    if (change <= -TREND_STEADY_PA) {
        return PRESSURE_TREND_FALLING;
    }

    return PRESSURE_TREND_STEADY;
}

static uint32_t HistoryService_Period(const Ds3231DateTime *now)
{
    uint32_t days = Calendar_DaysSince2000(now->year, now->month, now->day);

    return days * PERIODS_PER_DAY + (now->hours * 60U + now->minutes) / PERIOD_MINUTES;
}

static bool HistoryService_Save(uint32_t slot)
{
    if (eeprom == NULL) {
        return true;
    }

    const Sample *sample = &samples[slot];
    uint32_t pressure = sample->weather.pressure / PRESSURE_STEP_PA;

    StoredSample stored = {
        .period = sample->period,
        .temperature = (int16_t)sample->weather.temperature,
        .pressure = pressure > UINT16_MAX ? UINT16_MAX : (uint16_t)pressure,
    };

    return At24c32_Write(eeprom, HistoryService_Address(slot),
                         (const uint8_t *)&stored, sizeof(stored));
}

static uint16_t HistoryService_Address(uint32_t slot)
{
    return (uint16_t)(STORAGE_HISTORY_ADDRESS + slot * sizeof(StoredSample));
}
