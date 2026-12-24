/*
 * timer.h
 *
 * Periodic update interrupt on a general-purpose timer.
 *
 * Hides: PSC/ARR calculation from the actual timer clock, the update
 * event that loads PSC, the update flag (rc_w0) and which NVIC vector
 * serves each timer. The interrupt handlers live here and call the
 * registered callback.
 *
 * Contract:
 *   - Supported timers: TIM2..TIM5 (APB1).
 *   - The caller enables the timer clock in RCC before Timer_StartPeriodic().
 *   - A timer used here is not used for PWM at the same time.
 *   - The callback runs in interrupt context: keep it short.
 */

#ifndef TIMER_H_
#define TIMER_H_

#include <stdint.h>
#include "stm32f407xx.h"

typedef void (*TimerCallback)(void);

// Clock that feeds TIM2..TIM7 and TIM12..TIM14 (APB1 timers)
uint32_t Timer_GetApb1ClockHz(void);

// Calls callback every periodMs (1..6553) from the timer update interrupt.
// priority: NVIC priority 0..15, lower number = more urgent
void Timer_StartPeriodic(TIM_TypeDef *tim, uint32_t periodMs, uint32_t priority,
                         TimerCallback callback);

void Timer_SetTickHz(TIM_TypeDef *tim, uint32_t tickHz);

#endif /* TIMER_H_ */
