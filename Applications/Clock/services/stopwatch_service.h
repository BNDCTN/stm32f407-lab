/*
 * stopwatch_service.h - Clock
 *
 * Measures time up to a millisecond. The counting is done by a hardware counter: the
 * service starts, stops and reads it.
 */

#ifndef STOPWATCH_SERVICE_H_
#define STOPWATCH_SERVICE_H_

#include <stdint.h>

typedef void (*StopwatchControl)(void);
typedef uint32_t (*StopwatchRead)(void);

typedef enum {
    STOPWATCH_STATE_IDLE,       // at 0
    STOPWATCH_STATE_RUNNING,
    STOPWATCH_STATE_PAUSED,
} StopwatchState;

// The counter is stopped at 0 when Init is called. readMs: milliseconds since reset
void StopwatchService_Init(StopwatchControl start, StopwatchControl stop,
                           StopwatchControl reset, StopwatchRead readMs);

// IDLE and PAUSED: counts on. Otherwise ignored
void StopwatchService_Start(void);

// Only in RUNNING, otherwise ignored
void StopwatchService_Pause(void);

// From any state back to IDLE at 0
void StopwatchService_Reset(void);

StopwatchState StopwatchService_State(void);

uint32_t StopwatchService_ElapsedMs(void);

#endif /* STOPWATCH_SERVICE_H_ */
