/*
 * history_service.h - Clock
 *
 * Weather of the last 24 hours, one sample every 12 minutes. Kept in RAM:
 * starts empty after a reset.
 */

#ifndef HISTORY_SERVICE_H_
#define HISTORY_SERVICE_H_

#include <stdint.h>
#include "bmp280.h"
#include "ds3231.h"

#define HISTORY_SAMPLES_PER_HOUR    5U
#define HISTORY_SIZE                (24U * HISTORY_SAMPLES_PER_HOUR)

typedef enum {
    PRESSURE_TREND_UNKNOWN,
    PRESSURE_TREND_FALLING,
    PRESSURE_TREND_STEADY,
    PRESSURE_TREND_RISING,
} PressureTrend;

// Call once a second. NULL: there is no data yet
void HistoryService_Update(const Ds3231DateTime *now, const Bmp280Data *weather);

// 0..HISTORY_SIZE
uint32_t HistoryService_Count(void);

// age: 0 is the newest sample, must be less than the count (ASSERT)
const Bmp280Data *HistoryService_Get(uint32_t age);

// Change over the last 3 hours, unknown until the history is that long
PressureTrend HistoryService_PressureTrend(void);

#endif /* HISTORY_SERVICE_H_ */
