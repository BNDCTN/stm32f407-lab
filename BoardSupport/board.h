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
    BOARD_LED_BLUE,     // LD6
    BOARD_LED_RED,      // LD5
    BOARD_LED_GREEN,    // LD4
    BOARD_LED_ORANGE,   // LD3
    BOARD_LED_EXTERNAL, // wired by hand to PA1
    BOARD_LED_COUNT
} BoardLed;

#define BOARD_LED_LEVEL_MAX 1000U   // full brightness

// Brings up all board hardware: clocks, pins, PWM, system tick.
// All LEDs start switched off.
void Board_Init(void);

// level: 0..BOARD_LED_LEVEL_MAX
void Board_LedSetLevel(BoardLed led, uint16_t level);

// Plays levels[] on the LED forever without the CPU: one level per 1 ms.
// On-board LEDs only (they share the timer that drives the DMA).
// levels must stay alive (static), values 0..BOARD_LED_LEVEL_MAX.
// One pattern at a time: a new call replaces the previous one.
// The pattern owns the LED: Board_LedSetLevel() on it is overwritten within 1 ms.
void Board_LedStartPattern(BoardLed led, const uint16_t *levels, uint16_t count);

// Event handlers run in interrupt context - keep them short.
// ALL board event handlers run at the same interrupt priority, so they
// never interrupt each other: data used only by handlers needs no locking.
typedef void (*BoardEventHandler)(void);

// Raw (not debounced) state of the user button B1
bool Board_ButtonIsPressed(void);

// Calls onEdge on every raw change of B1, both press and release.
// Not debounced: contact bounce gives several calls per press.
void Board_ButtonEnableEdgeInterrupt(BoardEventHandler onEdge);

// Rotary encoder: calls onChange on every edge of channel A or B
// (bounce included). Read both channels inside the handler.
void Board_EncoderEnableInterrupt(BoardEventHandler onChange);

bool Board_EncoderChannelAIsHigh(void);
bool Board_EncoderChannelBIsHigh(void);

// Calls onPeriod every periodMs (1..6553)
void Board_StartPeriodicEvent(uint32_t periodMs, BoardEventHandler onPeriod);

#endif /* BOARD_H_ */
