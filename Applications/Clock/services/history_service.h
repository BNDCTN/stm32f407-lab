/*
 * history_service.h - Clock
 *
 * Weather of the last 24 hours, one sample every 12 minutes. Kept in the EEPROM too,
 * so it comes back after a power-off. The time without power stays a gap.
 */

#ifndef HISTORY_SERVICE_H_
#define HISTORY_SERVICE_H_

#include <stdbool.h>
#include <stdint.h>
#include "at24c32.h"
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

// Without this call the history works, but is lost at power-off.
// storage: static, shared with the other services.
// Returns false if the storage did not answer
bool HistoryService_Init(At24c32 *storage);

// Call once a second. Returns false if the storage did not answer
bool HistoryService_Update(const Ds3231DateTime *now, const Bmp280Data *weather);

// age: 0 is the current 12 minutes. NULL: no sample for that time
const Bmp280Data *HistoryService_Get(uint32_t age);

// Change over the last 3 hours
PressureTrend HistoryService_PressureTrend(void);

#endif /* HISTORY_SERVICE_H_ */
