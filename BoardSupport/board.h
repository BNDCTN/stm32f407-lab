/*
 * board.h
 *
 * STM32F407G-DISC1 board support: what is soldered on the board, the same for
 * every application. Parts connected by hand (display, encoder...) belong to
 * the application: Applications/X/wiring.c.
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
    BOARD_LED_COUNT
} BoardLed;

#define BOARD_LED_LEVEL_MAX 1000U   // full brightness

// Optional: 168 MHz from the crystal on the board instead of 16 MHz. Only before
// Board_Init(). Returns false if the crystal did not start: the board works at 16 MHz
bool Board_StartMaxClock(void);

// Common start of every application: known peripheral state and system tick.
// Call it first, only Board_StartMaxClock() may go before. It does NOT switch on LEDs
// or button: an application calls the Board_XxxInit() of the parts it uses, the rest
// stays off and its pins and timers are free. Using a part before its init triggers ASSERT.
void Board_Init(void);

// --- LEDs ---

// All LEDs start switched off. Occupies TIM4, and the pattern DMA1 Stream 6.
void Board_LedInit(void);

// level: 0..BOARD_LED_LEVEL_MAX
void Board_LedSetLevel(BoardLed led, uint16_t level);

// Plays levels[] on the LED forever without the CPU: one level per 1 ms.
// levels must stay alive (static), values 0..BOARD_LED_LEVEL_MAX.
// One pattern at a time: a new call replaces the previous one.
// The pattern owns the LED: Board_LedSetLevel() on it is overwritten within 1 ms.
void Board_LedStartPattern(BoardLed led, const uint16_t *levels, uint16_t count);

// --- Events ---

// Event handlers run in interrupt context - keep them short.
// ALL board event handlers run at the same interrupt priority, so they
// never interrupt each other: data used only by handlers needs no locking.
typedef void (*BoardEventHandler)(void);

// NVIC priority of every board event, lower number = more urgent (the tick has
// 15, the lowest). Use it in wiring.c too, so the rule above stays true.
#define BOARD_EVENT_IRQ_PRIORITY 5U

// Sleeps until a handler sets a bit in *pending, then takes and clears all of them
// at once. Only from the main loop with interrupts enabled (ASSERT)
uint32_t Board_WaitEvents(volatile uint32_t *pending);

// Takes and clears *count that a handler increments, so no increment is lost
// between the read and the clear. Only from the main loop (ASSERT)
uint32_t Board_TakeCount(volatile uint32_t *count);

// --- User button B1 ---

void Board_ButtonInit(void);

// Raw (not debounced) state
bool Board_ButtonIsPressed(void);

// Calls onEdge on every raw change of B1, both press and release.
// Not debounced: contact bounce gives several calls per press.
void Board_ButtonEnableEdgeInterrupt(BoardEventHandler onEdge);

// --- Periodic event ---

// Calls onPeriod every periodMs (1..6553). Needs no init. Occupies TIM2.
void Board_StartPeriodicEvent(uint32_t periodMs, BoardEventHandler onPeriod);

// --- Delay ---

// Waits at least ms and blocks the caller. Not from an interrupt (ASSERT)
void Board_WaitMs(uint32_t ms);

#endif /* BOARD_H_ */
