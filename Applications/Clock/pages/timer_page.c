/*
 * timer_page.c - Clock
 */

#include <stddef.h>
#include "timer_page.h"
#include "timer_settings_page.h"
#include "fault.h"
#include "navigator.h"
#include "services/time_service.h"
#include "services/timer_service.h"
#include "views/big_time_view.h"

#define STATUS_Y    52U

static void TimerPage_Draw(Canvas *canvas);
static void TimerPage_Primary(void);
static void TimerPage_Secondary(void);
static void TimerPage_Dismiss(void);
static const char *TimerPage_Title(TimerState state);
static const char *TimerPage_Hint(TimerState state);

const Page timerPage = {
    .draw = TimerPage_Draw,
    .primaryAction = TimerPage_Primary,
    .secondaryAction = TimerPage_Secondary,
};

static const Page finishedPage = {
    .draw = TimerPage_Draw,
    .primaryAction = TimerPage_Dismiss,
    .secondaryAction = TimerPage_Dismiss,
};

void TimerPage_OpenFinished(void)
{
    Navigator_Open(&finishedPage);
}

static void TimerPage_Draw(Canvas *canvas)
{
    ASSERT(canvas != NULL);

    TimerState state = TimerService_State();
    uint32_t remaining = TimerService_Remaining();

    BigTimeView_Draw(canvas, TimerPage_Title(state), (uint8_t)(remaining / 60U),
                     (uint8_t)(remaining % 60U));
    Canvas_DrawStringCentered(canvas, STATUS_Y, TimerPage_Hint(state), 1U);

    const Ds3231DateTime *now = TimeService_Now();

    if (state == TIMER_STATE_FINISHED && now != NULL && now->seconds % 2U != 0U) {
        Canvas_InvertRect(canvas, 0U, 0U, CANVAS_WIDTH, CANVAS_HEIGHT);
    }
}

static void TimerPage_Primary(void)
{
    switch (TimerService_State()) {
    case TIMER_STATE_IDLE:
    case TIMER_STATE_PAUSED:
        TimerService_Start();
        break;

    case TIMER_STATE_RUNNING:
        TimerService_Pause();
        break;

    case TIMER_STATE_STARTING:
    case TIMER_STATE_FINISHED:
    default:
        TimerService_Reset();
        break;
    }
}

static void TimerPage_Secondary(void)
{
    if (TimerService_State() == TIMER_STATE_IDLE) {
        TimerSettingsPage_Open();
    } else {
        TimerService_Reset();
    }
}

static void TimerPage_Dismiss(void)
{
    TimerService_Reset();
    Navigator_Close();
}

static const char *TimerPage_Title(TimerState state)
{
    switch (state) {
    case TIMER_STATE_STARTING:  return "GET READY";
    case TIMER_STATE_PAUSED:    return "PAUSED";
    case TIMER_STATE_FINISHED:  return "TIME IS UP";
    case TIMER_STATE_IDLE:
    case TIMER_STATE_RUNNING:
    default:                    return "TIMER";
    }
}

static const char *TimerPage_Hint(TimerState state)
{
    switch (state) {
    case TIMER_STATE_IDLE:      return "PRESS TO START";
    case TIMER_STATE_RUNNING:   return "PRESS TO PAUSE";
    case TIMER_STATE_PAUSED:    return "PRESS TO GO ON";
    case TIMER_STATE_STARTING:
    case TIMER_STATE_FINISHED:
    default:                    return "PRESS TO STOP";
    }
}
