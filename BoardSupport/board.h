/*
 * board.h
 *
 * STM32F407G-DISC1 board support: what is wired where.
 *
 * Hides: which pin, timer and channel each LED uses, button polarity,
 * which clocks must be enabled. Application code uses only this header
 * (and tick.h) and never sees registers.
 */

#ifndef BOARD_H_
#define BOARD_H_

#include <stdbool.h>
#include <stdint.h>

typedef enum {
	BOARD_LED_BLUE,		// LD6
	BOARD_LED_RED,		// LD5
    BOARD_LED_GREEN,    // LD4
    BOARD_LED_ORANGE,   // LD3
    BOARD_LED_COUNT
} BoardLed;

#define BOARD_LED_LEVEL_MAX 1000U   // full brightness

// Brings up all board hardware: clocks, pins, PWM, system tick.
// All LEDs start switched off.
void Board_Init(void);

// level: 0..BOARD_LED_LEVEL_MAX
void Board_LedSetLevel(BoardLed led, uint16_t level);

// Raw (not debounced) state of the user button B1
bool Board_ButtonIsPressed(void);

#endif /* BOARD_H_ */
