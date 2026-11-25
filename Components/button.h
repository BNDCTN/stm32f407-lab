/*
 * button.h
 *
 * Debounced push button.
 *
 * Component: knows nothing about pins, boards or what the press means.
 * The caller feeds raw samples and gets clean "pressed" events back.
 *
 * Hides: contact bounce.
 *
 * Every Button is an independent instance: two buttons on a board are
 * just two Button variables.
 */

#ifndef BUTTON_H_
#define BUTTON_H_

#include <stdbool.h>
#include <stdint.h>

// Fields are private: use only the functions below.
// The struct is in the header only so the caller can allocate it
// statically (this firmware does not use malloc).
typedef struct {
    uint8_t debounceSamples;
    uint8_t stableCount;
    bool stablePressed;
    bool lastRawPressed;
    bool pressEvent;
} Button;

// debounceSamples: equal samples in a row that confirm a new state (1..255).
// Debounce time = debounceSamples * period of Button_Update() calls.
void Button_Init(Button *button, uint8_t debounceSamples);

// Feeds one raw sample. Call it with a fixed period.
void Button_Update(Button *button, bool rawPressed);

// Returns true once per confirmed press, then clears the event
bool Button_WasPressed(Button *button);

#endif /* BUTTON_H_ */
