/*
 * time_service.h - Clock
 *
 * Current date and time from the DS3231.
 */

#ifndef TIME_SERVICE_H_
#define TIME_SERVICE_H_

#include <stdbool.h>
#include "ds3231.h"

// Sets the time if the clock lost it and starts the 1 Hz square wave.
// Returns false if the clock did not answer
bool TimeService_Init(Ds3231Read read, Ds3231Write write);

// Call once a second. Returns false if the clock did not answer
bool TimeService_Update(void);

// Returns false if the clock did not answer
bool TimeService_Set(Ds3231DateTime dateTime);

// NULL until the time is read or set for the first time
const Ds3231DateTime *TimeService_Now(void);

#endif /* TIME_SERVICE_H_ */
