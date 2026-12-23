/*
 * alarm_service.h - Clock
 *
 * Rings every day at the time from the settings: 30 seconds of ringing and a minute
 * of pause, 3 times, then it stops by itself. Dismiss stops it earlier.
 */

#ifndef ALARM_SERVICE_H_
#define ALARM_SERVICE_H_

#include <stdbool.h>
#include "ds3231.h"

typedef enum {
    ALARM_EVENT_NONE,
    ALARM_EVENT_STARTED,
    ALARM_EVENT_FINISHED,       // by itself, not by Dismiss
} AlarmEvent;

// Call once a second. NULL: the time is not known yet
AlarmEvent AlarmService_Update(const Ds3231DateTime *now);

// Also during the pauses
bool AlarmService_IsRinging(void);

void AlarmService_Dismiss(void);

#endif /* ALARM_SERVICE_H_ */
