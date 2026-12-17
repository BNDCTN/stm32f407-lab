/*
 * press_detector.c
 */

#include <stddef.h>
#include "press_detector.h"
#include "fault.h"

void PressDetector_Init(PressDetector *detector, uint32_t debounceMs, uint32_t longPressMs)
{
    ASSERT(detector != NULL);
    ASSERT(debounceMs > 0U);
    ASSERT(longPressMs > debounceMs);

    detector->debounceMs = debounceMs;
    detector->longPressMs = longPressMs;
    detector->rawPressed = false;
    detector->rawChangedMs = 0U;
    detector->pressed = false;
    detector->pressedMs = 0U;
    detector->longReported = false;
}

PressAction PressDetector_Update(PressDetector *detector, uint32_t nowMs, bool rawPressed)
{
    ASSERT(detector != NULL);

    if (rawPressed != detector->rawPressed) {
        detector->rawPressed = rawPressed;
        detector->rawChangedMs = nowMs;
    }

    bool stable = nowMs - detector->rawChangedMs >= detector->debounceMs;

    if (stable && rawPressed != detector->pressed) {
        detector->pressed = rawPressed;

        if (rawPressed) {
            detector->pressedMs = nowMs;
            detector->longReported = false;
            return PRESS_NONE;
        }

        return detector->longReported ? PRESS_NONE : PRESS_SHORT;
    }

    if (detector->pressed && !detector->longReported
        && nowMs - detector->pressedMs >= detector->longPressMs) {
        detector->longReported = true;
        return PRESS_LONG;
    }

    return PRESS_NONE;
}
