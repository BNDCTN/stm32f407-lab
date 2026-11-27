/*
 * button.h
 *
 * Debounced push button, driven by edges (interrupts).
 *
 * Component: knows nothing about pins, boards, interrupts or what the press
 * means. The caller reports every raw edge with the current time and gets
 * back whether that edge is a real press.
 *
 * Hides: contact bounce. Rule: an edge is a press only if the button was
 * quiet (no edges) for at least debounceMs before it and reads pressed now.
 * Bounce edges come in a burst, so only the first edge of a burst counts;
 * the release burst starts with a "released" edge, so it is never a press.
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
    uint32_t debounceMs;
    uint32_t lastEdgeMs;
    bool     hadEdge;
} Button;

// debounceMs: quiet time that separates two presses (> 0)
void Button_Init(Button *button, uint32_t debounceMs);

// Call on EVERY raw edge, both press and release.
// nowMs: current time, rawPressed: button level right now.
// Returns true if this edge is a new press.
bool Button_OnEdge(Button *button, uint32_t nowMs, bool rawPressed);

#endif /* BUTTON_H_ */
