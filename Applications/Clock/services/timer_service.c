/*
 * timer_service.c - Clock
 */

#include "fault.h"
#include "timer_service.h"
#include "notification_service.h"

#define START_BEEPS         3U
#define FINISH_BEEPS        5U

typedef enum {
    TIMER_EVENT_NONE = 0,
    TIMER_EVENT_START,
    TIMER_EVENT_READY,
    TIMER_EVENT_PAUSE,
    TIMER_EVENT_STOP,
    TIMER_EVENT_TIMEOUT,
    TIMER_EVENT_COUNT
} TimerEvent;

static const TimerState transitions[TIMER_STATE_COUNT][TIMER_EVENT_COUNT] = {
    [TIMER_STATE_IDLE] = {
        [TIMER_EVENT_START] = TIMER_STATE_STARTING
    },

    [TIMER_STATE_STARTING] = {
        [TIMER_EVENT_READY] = TIMER_STATE_RUNNING,
        [TIMER_EVENT_STOP] = TIMER_STATE_IDLE
    },

    [TIMER_STATE_RUNNING] = {
        [TIMER_EVENT_PAUSE] = TIMER_STATE_PAUSED,
        [TIMER_EVENT_STOP] = TIMER_STATE_IDLE,
        [TIMER_EVENT_TIMEOUT] = TIMER_STATE_FINISHED
    },

    [TIMER_STATE_PAUSED] = {
        [TIMER_EVENT_START] = TIMER_STATE_RUNNING,
        [TIMER_EVENT_STOP] = TIMER_STATE_IDLE
    },

    [TIMER_STATE_FINISHED] = {
        [TIMER_EVENT_STOP] = TIMER_STATE_IDLE
    }
};

static void TimerService_ProcessEvent(TimerEvent event);

static TimerState currentState = TIMER_STATE_IDLE;
static uint32_t duration = 0U;
static uint32_t remaining = 0U;
static uint8_t startBeepsLeft = START_BEEPS;

void TimerService_Update(uint32_t elapsedSeconds)
{
    switch (currentState) {
    case TIMER_STATE_STARTING:
        if (startBeepsLeft > 0U) {
            startBeepsLeft--;
            NotificationService_Beep();
        } else {
            NotificationService_BeepLong();
            TimerService_ProcessEvent(TIMER_EVENT_READY);
        }
        break;

    case TIMER_STATE_RUNNING:
        ASSERT(remaining > 0U);

        remaining = elapsedSeconds >= remaining
            ? 0U
            : remaining - elapsedSeconds;

        if (remaining == 0U) {
            NotificationService_BeepLong();
            TimerService_ProcessEvent(TIMER_EVENT_TIMEOUT);
        } else if (remaining <= FINISH_BEEPS) {
            NotificationService_Beep();
        }
        break;

    default:
        break;
    }
}

void TimerService_SetDuration(uint32_t seconds)
{
    if (currentState != TIMER_STATE_IDLE) {
        return;
    }
    duration = seconds > TIMER_MAX_SECONDS ? TIMER_MAX_SECONDS : seconds;
    remaining = duration;
}

uint32_t TimerService_Duration(void)
{
    return duration;
}

void TimerService_Start(void)
{
    if (duration == 0U) {
        return;
    }
    TimerService_ProcessEvent(TIMER_EVENT_START);
}

void TimerService_Pause(void)
{
    TimerService_ProcessEvent(TIMER_EVENT_PAUSE);
}

void TimerService_Reset(void)
{
    TimerService_ProcessEvent(TIMER_EVENT_STOP);
    remaining = duration;
    startBeepsLeft = START_BEEPS;
}

TimerState TimerService_State(void)
{
    return currentState;
}

uint32_t TimerService_Remaining(void)
{
    return remaining;
}

static void TimerService_ProcessEvent(TimerEvent event)
{
    ASSERT(currentState > TIMER_STATE_INVALID && currentState < TIMER_STATE_COUNT);
    ASSERT(event > TIMER_EVENT_NONE && event < TIMER_EVENT_COUNT);

    TimerState next = transitions[currentState][event];

    if (next != TIMER_STATE_INVALID) {
        currentState = next;
    }
}
