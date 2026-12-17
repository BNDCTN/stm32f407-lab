/*
 * controls.h - Clock
 *
 * The rotary encoder and its button.
 */

#ifndef CONTROLS_H_
#define CONTROLS_H_

#include <stdint.h>
#include "board.h"
#include "press_detector.h"

// onTurn: called from the interrupt after every step
void Controls_Init(BoardEventHandler onTurn);

// Steps since the last call: > 0 clockwise
int32_t Controls_TakeSteps(void);

// Call every few ms
PressAction Controls_UpdateButton(uint32_t nowMs);

#endif /* CONTROLS_H_ */
