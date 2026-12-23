/*
 * notification_service.h - Clock
 *
 * Signals: the LED now, the buzzer later.
 */

#ifndef NOTIFICATION_SERVICE_H_
#define NOTIFICATION_SERVICE_H_

#include <stdbool.h>
#include <stdint.h>

// pattern: duty 0..1000, one value per millisecond
typedef void (*NotificationPlay)(const uint16_t *pattern, uint16_t size, bool loop);
typedef void (*NotificationStop)(void);

void NotificationService_Init(NotificationPlay play, NotificationStop stop);

// One short beep, ends by itself. Ignored while the alarm rings
void NotificationService_Beep(void);

// Like Beep, but longer: for an event, not for a tick of a countdown
void NotificationService_BeepLong(void);

void NotificationService_StartAlarm(void);

void NotificationService_StopAlarm(void);

#endif /* NOTIFICATION_SERVICE_H_ */
