/*
 * counter.h
 *
 * A 32-bit timer as a free-running counter: no interrupts, the time is read from CNT.
 * While the timer is stopped, the time stands.
 *
 * Contract:
 *   - Supported timers: TIM2 and TIM5 (32-bit CNT).
 *   - The caller enables the timer clock in RCC before Counter_Init().
 *   - A timer used here is not used by timer.h or pwm.h at the same time.
 */

#ifndef COUNTER_H_
#define COUNTER_H_

#include <stdint.h>
#include "stm32f407xx.h"

// Supports 32-bit timers (TIM2 and TIM5).
// Leaves the counter stopped at 0.
// The required prescaler divider must be in range 1..65536.
// Wraps around after 2^32 ticks.
void Counter_Init(TIM_TypeDef *tim, uint32_t tickHz);

void Counter_Start(TIM_TypeDef *tim);

void Counter_Stop(TIM_TypeDef *tim);

// Stops and goes back to 0
void Counter_Reset(TIM_TypeDef *tim);

// Ticks since the last reset, wraps around after 2^32
uint32_t Counter_Read(const TIM_TypeDef *tim);

#endif /* COUNTER_H_ */
