/*
 * stopwatch_service.c - Clock
 */

#include <stddef.h>
#include "stopwatch_service.h"
#include "fault.h"

typedef struct {
    StopwatchControl startCallback;
    StopwatchControl stopCallback;
    StopwatchControl resetCallback;
    StopwatchRead readMsCallback;
} StopwatchService;

static StopwatchService service;
static StopwatchState state = STOPWATCH_STATE_IDLE;

void StopwatchService_Init(StopwatchControl start, StopwatchControl stop,
                           StopwatchControl reset, StopwatchRead readMs)
{
    service.startCallback = start;
    service.stopCallback = stop;
    service.resetCallback = reset;
    service.readMsCallback = readMs;

    if (service.resetCallback != NULL) {
        service.resetCallback();
    }

    state = STOPWATCH_STATE_IDLE;
}

void StopwatchService_Start(void)
{
    if (state == STOPWATCH_STATE_RUNNING) {
        return;
    }

    if (service.startCallback != NULL) {
        service.startCallback();
    }

    state = STOPWATCH_STATE_RUNNING;
}

void StopwatchService_Pause(void)
{
    if (state != STOPWATCH_STATE_RUNNING) {
        return;
    }

    if (service.stopCallback != NULL) {
        service.stopCallback();
    }

    state = STOPWATCH_STATE_PAUSED;
}

void StopwatchService_Reset(void)
{
    if (state == STOPWATCH_STATE_IDLE) {
        return;
    }

    if (service.resetCallback != NULL) {
        service.resetCallback();
    }

    state = STOPWATCH_STATE_IDLE;
}

StopwatchState StopwatchService_State(void)
{
    return state;
}

uint32_t StopwatchService_ElapsedMs(void)
{
    if (service.readMsCallback != NULL) {
        return service.readMsCallback();
    }

    return 0U;
}
