/*
 * timer_service.h - Clock
 *
 * Counts a set duration down to zero, one step a second. Beeps once a second: 3 times
 * and once more at the start, on the last 5 seconds and once more at zero.
 */

#ifndef TIMER_SERVICE_H_
#define TIMER_SERVICE_H_

#include <stdint.h>

#define TIMER_MAX_SECONDS   (99U * 60U + 59U)       // "99:59" on the screen

typedef enum {
    TIMER_STATE_INVALID,
    TIMER_STATE_IDLE,           // shows the duration, can be set
    TIMER_STATE_STARTING,       // the beeps before the start
    TIMER_STATE_RUNNING,
    TIMER_STATE_PAUSED,
    TIMER_STATE_FINISHED,       // stays until Reset
    TIMER_STATE_COUNT,
} TimerState;

// Call on every clock second. elapsedSeconds: since the last call, more than 1 when
// seconds were missed
void TimerService_Update(uint32_t elapsedSeconds);

// Only in IDLE, otherwise ignored. seconds up to TIMER_MAX_SECONDS
void TimerService_SetDuration(uint32_t seconds);

uint32_t TimerService_Duration(void);

// IDLE: starts with the beeps, PAUSED: goes on. Otherwise ignored.
// A zero duration does not start
void TimerService_Start(void);

// Only in RUNNING, otherwise ignored
void TimerService_Pause(void);

// From any state back to IDLE with the whole duration
void TimerService_Reset(void);

TimerState TimerService_State(void);

// Seconds left. IDLE and STARTING: the whole duration, FINISHED: 0
uint32_t TimerService_Remaining(void);

#endif /* TIMER_SERVICE_H_ */
