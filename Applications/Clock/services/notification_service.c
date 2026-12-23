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
#define LONG_BEEP_MS        300U

// One more value than the length: the output keeps the last value, 0
static uint16_t alarmPattern[ALARM_PATTERN_SIZE];
static uint16_t beepPattern[BEEP_MS + 1U];
static uint16_t longBeepPattern[LONG_BEEP_MS + 1U];

static NotificationPlay signalPlay = NULL;
static NotificationStop signalStop = NULL;
static bool alarmRinging = false;

static void NotificationService_FillBeep(uint16_t *pattern, uint16_t size);
static void NotificationService_PlayOnce(const uint16_t *pattern, uint16_t size);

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

    NotificationService_FillBeep(beepPattern, sizeof(beepPattern) / sizeof(beepPattern[0]));
    NotificationService_FillBeep(longBeepPattern,
                                 sizeof(longBeepPattern) / sizeof(longBeepPattern[0]));
}

void NotificationService_Beep(void)
{
    NotificationService_PlayOnce(beepPattern, sizeof(beepPattern) / sizeof(beepPattern[0]));
}

void NotificationService_BeepLong(void)
{
    NotificationService_PlayOnce(longBeepPattern,
                                 sizeof(longBeepPattern) / sizeof(longBeepPattern[0]));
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

static void NotificationService_FillBeep(uint16_t *pattern, uint16_t size)
{
    ASSERT(size > 0U);

    for (uint16_t n = 0U; n < size - 1U; n++) {
        pattern[n] = DUTY_MAX;
    }

    pattern[size - 1U] = 0U;
}

static void NotificationService_PlayOnce(const uint16_t *pattern, uint16_t size)
{
    ASSERT(signalPlay != NULL);

    if (!alarmRinging) {
        signalPlay(pattern, size, false);
    }
}
