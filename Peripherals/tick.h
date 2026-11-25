/*
 * tick.h
 *
 * 1 ms system time based on SysTick.
 *
 * The header deliberately has no CMSIS includes: application code may use
 * time without seeing any registers.
 */

#ifndef TICK_H_
#define TICK_H_

#include <stdint.h>

// Relies on SystemCoreClock being up to date
void Tick_Init(void);

// Wraps around after ~49 days: compare times as (now - start) >= period
uint32_t Tick_GetMs(void);

#endif /* TICK_H_ */
