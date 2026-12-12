/*
 * wiring.h - Sandbox
 *
 * What is connected to the board by hand in this project.
 * What is soldered on the board is in board.h.
 *
 *   part                   board
 *   dimmer LED             PA1
 *   encoder A              PE7
 *   encoder B              PE8
 *   encoder common pin     GND
 */

#ifndef WIRING_H_
#define WIRING_H_

#include <stdbool.h>
#include <stdint.h>
#include "board.h"

// Call all of these after Board_Init()

// --- Dimmer LED ---

// Starts switched off. Occupies TIM5
void Wiring_DimmerLedInit(void);

// level: 0..BOARD_LED_LEVEL_MAX, the same scale as the on-board LEDs
void Wiring_DimmerLedSetLevel(uint16_t level);

// --- Rotary encoder ---

void Wiring_EncoderInit(void);

// Calls onChange on every edge of channel A or B
// (bounce included). Read both channels inside the handler.
void Wiring_EncoderEnableInterrupt(BoardEventHandler onChange);

bool Wiring_EncoderChannelAIsHigh(void);
bool Wiring_EncoderChannelBIsHigh(void);

#endif /* WIRING_H_ */
