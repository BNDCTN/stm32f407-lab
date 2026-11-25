/*
 * button.c
 */

#include <stddef.h>
#include "button.h"
#include "fault.h"

void Button_Init(Button *button, uint8_t debounceSamples)
{
    ASSERT(button != NULL);
    ASSERT(debounceSamples > 0U);

    button->debounceSamples = debounceSamples;
    button->stableCount = 0U;
    button->stablePressed = false;
    button->lastRawPressed = false;
    button->pressEvent = false;
}

void Button_Update(Button *button, bool rawPressed)
{
    ASSERT(button != NULL);

    // Any change of the raw level restarts the debounce interval
    if (rawPressed != button->lastRawPressed) {
        button->lastRawPressed = rawPressed;
        button->stableCount = 0U;
    }

    if (rawPressed == button->stablePressed) {
        button->stableCount = 0U;
        return;
    }

    // Always below debounceSamples here (reset when reached), so no overflow
    button->stableCount++;

    if (button->stableCount >= button->debounceSamples) {
        button->stablePressed = rawPressed;
        button->stableCount = 0U;

        if (button->stablePressed) {
            button->pressEvent = true;
        }
    }
}

bool Button_WasPressed(Button *button)
{
    ASSERT(button != NULL);

    bool event = button->pressEvent;
    button->pressEvent = false;
    return event;
}
