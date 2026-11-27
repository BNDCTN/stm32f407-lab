/*
 * button.c
 */

#include <stddef.h>
#include "button.h"
#include "fault.h"

void Button_Init(Button *button, uint32_t debounceMs)
{
    ASSERT(button != NULL);
    ASSERT(debounceMs > 0U);

    button->debounceMs = debounceMs;
    button->lastEdgeMs = 0U;
    button->hadEdge = false;
}

bool Button_OnEdge(Button *button, uint32_t nowMs, bool rawPressed)
{
    ASSERT(button != NULL);

    // Unsigned subtraction stays correct when the ms counter wraps around
    bool wasQuiet = !button->hadEdge
                 || (uint32_t)(nowMs - button->lastEdgeMs) >= button->debounceMs;

    // Every edge, bounce included, restarts the quiet interval
    button->lastEdgeMs = nowMs;
    button->hadEdge = true;

    return wasQuiet && rawPressed;
}
