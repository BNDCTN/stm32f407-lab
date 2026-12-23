/*
 * notification_service.c - Clock
 */

#include <stddef.h>
#include <math.h>
#include "notification_service.h"
#include "fault.h"

#define DUTY_MAX            1000U
#define ALARM_PATTERN_SIZE  1000U
#define BEEP_MS             100U
#define BEEP_PATTERN_SIZE   (BEEP_MS + 1U)      // the output keeps the last value: 0

static uint16_t alarmPattern[ALARM_PATTERN_SIZE];
static uint16_t beepPattern[BEEP_PATTERN_SIZE];

static NotificationPlay signalPlay = NULL;
static NotificationStop signalStop = NULL;
static bool alarmRinging = false;

void NotificationService_Init(NotificationPlay play, NotificationStop stop)
{
    ASSERT(play != NULL);
    ASSERT(stop != NULL);

    signalPlay = play;
    signalStop = stop;

    for (uint32_t n = 0U; n < ALARM_PATTERN_SIZE; n++) {
        float angle = 2.0f * (float)M_PI * (float)n / (float)ALARM_PATTERN_SIZE;
        alarmPattern[n] = (uint16_t)((float)DUTY_MAX * (1.0f - cosf(angle)) / 2.0f);
    }

    for (uint32_t n = 0U; n < BEEP_MS; n++) {
        beepPattern[n] = DUTY_MAX;
    }

    beepPattern[BEEP_MS] = 0U;
}

void NotificationService_Beep(void)
{
    ASSERT(signalPlay != NULL);

    if (!alarmRinging) {
        signalPlay(beepPattern, BEEP_PATTERN_SIZE, false);
    }
}

void NotificationService_StartAlarm(void)
{
    ASSERT(signalPlay != NULL);

    alarmRinging = true;
    signalPlay(alarmPattern, ALARM_PATTERN_SIZE, true);
}

void NotificationService_StopAlarm(void)
{
    if (!alarmRinging) {
        return;
    }

    alarmRinging = false;
    signalStop();
}
