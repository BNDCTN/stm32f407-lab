/*
 * stopwatch_page.c - Clock
 */

#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include "stopwatch_page.h"
#include "fault.h"
#include "font5x7.h"
#include "services/stopwatch_service.h"

#define TITLE_Y             4U
#define TIME_Y              20U
#define HINT_Y              52U
#define MINUTES_SCALE       3U      // "00:00.0" fills the width
#define HOURS_SCALE         2U      // "000:00:00" would not fit at 3
#define HOURS_Y_OFFSET      ((MINUTES_SCALE - HOURS_SCALE) * FONT5X7_HEIGHT / 2U)
#define SECONDS_PER_HOUR    3600U

static void StopwatchPage_Draw(Canvas *canvas);
static void StopwatchPage_Primary(void);
static const char *StopwatchPage_Hint(StopwatchState state);

const Page stopwatchPage = {
    .draw = StopwatchPage_Draw,
    .primaryAction = StopwatchPage_Primary,
    .secondaryAction = StopwatchService_Reset,
};

static void StopwatchPage_Draw(Canvas *canvas)
{
    ASSERT(canvas != NULL);

    uint32_t elapsedMs = StopwatchService_ElapsedMs();
    uint32_t seconds = elapsedMs / 1000U;
    char time[16];

    Canvas_DrawStringCentered(canvas, TITLE_Y, "STOPWATCH", 1U);

    if (seconds < SECONDS_PER_HOUR) {
        snprintf(time, sizeof(time), "%02" PRIu32 ":%02" PRIu32 ".%" PRIu32,
                 seconds / 60U, seconds % 60U, elapsedMs / 100U % 10U);
        Canvas_DrawStringCentered(canvas, TIME_Y, time, MINUTES_SCALE);
    } else {
        snprintf(time, sizeof(time), "%" PRIu32 ":%02" PRIu32 ":%02" PRIu32,
                 seconds / SECONDS_PER_HOUR, seconds / 60U % 60U, seconds % 60U);
        Canvas_DrawStringCentered(canvas, TIME_Y + HOURS_Y_OFFSET, time, HOURS_SCALE);
    }

    Canvas_DrawStringCentered(canvas, HINT_Y, StopwatchPage_Hint(StopwatchService_State()),
                              1U);
}

static void StopwatchPage_Primary(void)
{
    if (StopwatchService_State() == STOPWATCH_STATE_RUNNING) {
        StopwatchService_Pause();
    } else {
        StopwatchService_Start();
    }
}

static const char *StopwatchPage_Hint(StopwatchState state)
{
    switch (state) {
    case STOPWATCH_STATE_RUNNING:   return "PRESS TO PAUSE";
    case STOPWATCH_STATE_PAUSED:    return "PRESS TO GO ON";
    case STOPWATCH_STATE_IDLE:
    default:                        return "PRESS TO START";
    }
}
