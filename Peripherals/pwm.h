/*
 * pwm.h
 *
 * Edge-aligned PWM (mode 1, active-high) on a general-purpose timer.
 *
 * Hides: PSC/ARR calculation from the actual timer clock (APB prescaler
 * included), CCMR1/CCMR2 field layout per channel, preload registers
 * and the update event required before start.
 *
 * Duty is given in permille (0..PWM_DUTY_MAX), so callers never see ARR.
 *
 * Contract:
 *   - Supported timers: TIM2..TIM5 (APB1, 4 channels each).
 *     TIM1/TIM8 need BDTR.MOE, TIM9..TIM14 have fewer channels - not supported.
 *   - Channels: 1..4.
 *   - The caller enables the timer clock in RCC before Pwm_Init().
 *   - Call order: Pwm_Init() -> Pwm_EnableChannel() per channel -> Pwm_Start().
 *   - Invalid arguments are programmer errors and trigger ASSERT.
 */

#ifndef PWM_H_
#define PWM_H_

#include <stdint.h>
#include "stm32f407xx.h"

#define PWM_DUTY_MAX 1000U  // 100.0 %

// pwmFrequencyHz must satisfy:  1 <= timer clock / (pwmFrequencyHz * PWM_DUTY_MAX) <= 65536.
// The divider is an integer, so the frequency is exact only when it divides evenly.
void Pwm_Init(TIM_TypeDef *tim, uint32_t pwmFrequencyHz);

// The output starts at 0 % duty
void Pwm_EnableChannel(TIM_TypeDef *tim, uint8_t channel);

void Pwm_Start(TIM_TypeDef *tim);

// duty: 0..PWM_DUTY_MAX, larger values are clamped.
// The new duty applies from the next PWM period.
void Pwm_SetDuty(TIM_TypeDef *tim, uint8_t channel, uint16_t duty);

// --- Duty from DMA: one 16-bit duty value per PWM period ---

// Where DMA has to write the duty of a channel. TIM3/TIM4 only: TIM2/TIM5 have
// 32-bit CCRx, and the APB bridge would copy a 16-bit write into both halves.
volatile void *Pwm_GetDutyAddress(TIM_TypeDef *tim, uint8_t channel);

// Starts a DMA request (TIMx_UP) at every PWM period. Start the DMA stream first.
void Pwm_EnableDmaRequest(TIM_TypeDef *tim);

#endif /* PWM_H_ */
