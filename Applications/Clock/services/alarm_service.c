/*
 * alarm_service.c - Clock
 */

#include <stddef.h>
#include <stdint.h>
#include "alarm_service.h"
#include "settings_service.h"
#include "notification_service.h"

#define RING_SECONDS    30U
#define PAUSE_SECONDS   60U
#define RING_COUNT      3U
#define CYCLE_SECONDS   (RING_SECONDS + PAUSE_SECONDS)
#define TOTAL_SECONDS   ((RING_COUNT - 1U) * CYCLE_SECONDS + RING_SECONDS)

#define NO_MINUTE       UINT32_MAX

static bool ringing = false;
static uint32_t ringingSeconds = 0U;
static uint32_t startedMinute = NO_MINUTE;

static AlarmEvent AlarmService_Continue(void);
static bool AlarmService_IsDue(const Ds3231DateTime *now);

AlarmEvent AlarmService_Update(const Ds3231DateTime *now)
{
    if (now == NULL) {
        return ALARM_EVENT_NONE;
    }

    if (ringing) {
        return AlarmService_Continue();
    }

    // A dismissed alarm does not start again while its minute lasts
    uint32_t minute = now->hours * 60U + now->minutes;

    if (minute == startedMinute) {
        return ALARM_EVENT_NONE;
    }

    startedMinute = NO_MINUTE;

    if (!AlarmService_IsDue(now)) {
        return ALARM_EVENT_NONE;
    }

    startedMinute = minute;
    ringing = true;
    ringingSeconds = 0U;
    NotificationService_StartAlarm();

    return ALARM_EVENT_STARTED;
}

bool AlarmService_IsRinging(void)
{
    return ringing;
}

void AlarmService_Dismiss(void)
{
    ringing = false;
    NotificationService_StopAlarm();
}

static AlarmEvent AlarmService_Continue(void)
{
    ringingSeconds++;

    if (ringingSeconds >= TOTAL_SECONDS) {
        AlarmService_Dismiss();
        return ALARM_EVENT_FINISHED;
    }

    uint32_t cycleSecond = ringingSeconds % CYCLE_SECONDS;

    if (cycleSecond == 0U) {
        NotificationService_StartAlarm();
    } else if (cycleSecond == RING_SECONDS) {
        NotificationService_StopAlarm();
    }

    return ALARM_EVENT_NONE;
}

static bool AlarmService_IsDue(const Ds3231DateTime *now)
{
    const AlarmSettings *alarm = &SettingsService_Get()->alarm;

    return alarm->enabled && now->hours == alarm->hours && now->minutes == alarm->minutes;
}
