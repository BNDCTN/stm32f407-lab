/*
 * press_detector.h
 *
 * Short and long presses of a button whose level is sampled periodically.
 * A long press is reported while the button is still held, a short one on release.
 */

#ifndef PRESS_DETECTOR_H_
#define PRESS_DETECTOR_H_

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    PRESS_NONE,
    PRESS_SHORT,
    PRESS_LONG,
} PressAction;

typedef struct {
    uint32_t debounceMs;
    uint32_t longPressMs;
    bool rawPressed;
    uint32_t rawChangedMs;
    bool pressed;
    uint32_t pressedMs;
    bool longReported;
} PressDetector;

void PressDetector_Init(PressDetector *detector, uint32_t debounceMs, uint32_t longPressMs);

// Call every few ms, more often than debounceMs
PressAction PressDetector_Update(PressDetector *detector, uint32_t nowMs, bool rawPressed);

#endif /* PRESS_DETECTOR_H_ */
