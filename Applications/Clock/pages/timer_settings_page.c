/*
 * timer_settings_page.c - Clock
 */

#include <stddef.h>
#include "timer_settings_page.h"
#include "fault.h"
#include "navigator.h"
#include "page.h"
#include "services/timer_service.h"
#include "views/big_time_view.h"

#define MINUTES_COUNT   ((int32_t)(TIMER_MAX_SECONDS / 60U) + 1)

static uint8_t minutes;
static uint8_t seconds;
static BigTimeField field;

_Static_assert(TIMER_MAX_SECONDS / 60U <= UINT8_MAX, "the minutes must fit the draft");

static void TimerSettingsPage_Draw(Canvas *canvas);
static void TimerSettingsPage_Turn(int32_t steps);
static void TimerSettingsPage_Next(void);
static uint8_t TimerSettingsPage_Wrap(int32_t value, int32_t count);

static const Page timerSettingsPage = {
    .draw = TimerSettingsPage_Draw,
    .turn = TimerSettingsPage_Turn,
    .primaryAction = TimerSettingsPage_Next,
    .secondaryAction = Navigator_Close,
};

void TimerSettingsPage_Open(void)
{
    uint32_t duration = TimerService_Duration();

    minutes = (uint8_t)(duration / 60U);
    seconds = (uint8_t)(duration % 60U);
    field = BIG_TIME_FIELD_LEFT;

    Navigator_Open(&timerSettingsPage);
}

static void TimerSettingsPage_Draw(Canvas *canvas)
{
    ASSERT(canvas != NULL);

    BigTimeView_Draw(canvas, "SET TIMER", minutes, seconds);
    BigTimeView_Highlight(canvas, field);
}

static void TimerSettingsPage_Turn(int32_t steps)
{
    switch (field) {
    case BIG_TIME_FIELD_LEFT:
        minutes = TimerSettingsPage_Wrap(minutes + steps, MINUTES_COUNT);
        break;

    case BIG_TIME_FIELD_RIGHT:
        seconds = TimerSettingsPage_Wrap(seconds + steps, 60);
        break;

    default:
        break;
    }
}

static void TimerSettingsPage_Next(void)
{
    if (field < BIG_TIME_FIELD_COUNT - 1) {
        field++;
        return;
    }

    TimerService_SetDuration(minutes * 60U + seconds);
    Navigator_Close();
}

static uint8_t TimerSettingsPage_Wrap(int32_t value, int32_t count)
{
    int32_t wrapped = value % count;

    return (uint8_t)(wrapped < 0 ? wrapped + count : wrapped);
}
