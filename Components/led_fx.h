/*
 * led_fx.h
 *
 * "Breathing" LED effect: brightness fades in and out.
 *
 * Component: only computes brightness levels, does not drive any LED.
 * The caller decides which LED shows the level and how often to step.
 *
 * Hides: brightness state, direction changes, clamping at the limits.
 *
 * Every LedFx is an independent instance, one per LED.
 */

#ifndef LED_FX_H_
#define LED_FX_H_

#include <stdint.h>

typedef enum {
    LED_FX_BRIGHTENING,
    LED_FX_DIMMING
} LedFxDirection;

// Fields are private: use only the functions below.
// The struct is in the header only so the caller can allocate it statically.
typedef struct {
    uint16_t maxLevel;
    uint16_t step;
    uint16_t level;
    LedFxDirection direction;
} LedFx;

// step: level change per LedFx_Step() call (1..maxLevel).
// Starts from dark (level 0), brightening.
void LedFx_Init(LedFx *fx, uint16_t step, uint16_t maxLevel);

// Back to dark, brightening
void LedFx_Reset(LedFx *fx);

// Advances the effect by one step, returns the new level (0..maxLevel)
uint16_t LedFx_Step(LedFx *fx);

#endif /* LED_FX_H_ */
