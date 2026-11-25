/*
 * pwm.c
 */

#include <stdbool.h>
#include <stddef.h>
#include "pwm.h"
#include "fault.h"

#define PWM_MODE_1        6U        // OCxM = 110
#define PSC_MAX_DIVIDER   65536U    // PSC is 16-bit, divider = PSC + 1

static bool Pwm_IsSupportedTimer(const TIM_TypeDef *tim);
static uint32_t Pwm_GetTimerClockHz(void);
static volatile uint32_t *Pwm_GetCompareRegister(TIM_TypeDef *tim, uint8_t channel);

void Pwm_Init(TIM_TypeDef *tim, uint32_t pwmFrequencyHz)
{
    ASSERT(Pwm_IsSupportedTimer(tim));

    uint32_t timerClockHz = Pwm_GetTimerClockHz();

    // Checked by division, so pwmFrequencyHz * PWM_DUTY_MAX below cannot overflow
    ASSERT(pwmFrequencyHz > 0U);
    ASSERT(pwmFrequencyHz <= timerClockHz / PWM_DUTY_MAX);

    // One counter period = PWM_DUTY_MAX ticks, so CCR == duty in permille.
    // CCR = PWM_DUTY_MAX is above ARR, which gives a constant 100 % output.
    uint32_t divider = timerClockHz / (pwmFrequencyHz * PWM_DUTY_MAX);  // >= 1 here
    ASSERT(divider <= PSC_MAX_DIVIDER);

    tim->CR1 |= TIM_CR1_ARPE;       // ARR changes apply on update event, not mid-period
    tim->PSC = divider - 1U;
    tim->ARR = PWM_DUTY_MAX - 1U;
}

void Pwm_EnableChannel(TIM_TypeDef *tim, uint8_t channel)
{
    ASSERT(Pwm_IsSupportedTimer(tim));
    volatile uint32_t *ccr = Pwm_GetCompareRegister(tim, channel);

    *ccr = 0U;

    // Channels 1-2 live in CCMR1, channels 3-4 in CCMR2,
    // with the same layout shifted by 8 bits for the second channel.
    // CCxS can be written only while the channel is off (CCxE = 0),
    // so CCMR is configured before CCER.
    volatile uint32_t *ccmr = (channel <= 2U) ? &tim->CCMR1 : &tim->CCMR2;
    uint32_t ccmrShift = ((channel - 1U) % 2U) * 8U;

    uint32_t ccmrValue = *ccmr;
    ccmrValue &= ~((TIM_CCMR1_CC1S         // CCxS = 00: output compare
                  | TIM_CCMR1_OC1M
                  | TIM_CCMR1_OC1PE) << ccmrShift);
    ccmrValue |= ((PWM_MODE_1 << TIM_CCMR1_OC1M_Pos)
                | TIM_CCMR1_OC1PE) << ccmrShift;   // CCR preload: duty applies on next period
    *ccmr = ccmrValue;

    // Active-high output (CCxP = 0, CCxNP must stay 0 in output mode), then enable
    uint32_t ccerShift = (channel - 1U) * 4U;
    tim->CCER &= ~((TIM_CCER_CC1P | TIM_CCER_CC1NP) << ccerShift);
    tim->CCER |= TIM_CCER_CC1E << ccerShift;
}

void Pwm_Start(TIM_TypeDef *tim)
{
    ASSERT(Pwm_IsSupportedTimer(tim));

    // PSC is always buffered, and ARR/CCRx are buffered because preload is on:
    // the update event copies all of them into the active registers
    tim->EGR = TIM_EGR_UG;
    tim->CR1 |= TIM_CR1_CEN;
}

void Pwm_SetDuty(TIM_TypeDef *tim, uint8_t channel, uint16_t duty)
{
    ASSERT(Pwm_IsSupportedTimer(tim));
    volatile uint32_t *ccr = Pwm_GetCompareRegister(tim, channel);

    *ccr = (duty > PWM_DUTY_MAX) ? PWM_DUTY_MAX : duty;
}

static bool Pwm_IsSupportedTimer(const TIM_TypeDef *tim)
{
    return tim == TIM2 || tim == TIM3 || tim == TIM4 || tim == TIM5;
}

// All supported timers are on APB1.
// Timer clock = PCLK1 if the APB1 prescaler is 1, otherwise 2 * PCLK1
// (RM0090, clock tree). Relies on SystemCoreClock being up to date.
static uint32_t Pwm_GetTimerClockHz(void)
{
    uint32_t prescalerBits = (RCC->CFGR & RCC_CFGR_PPRE1) >> RCC_CFGR_PPRE1_Pos;
    uint32_t divShift = APBPrescTable[prescalerBits];
    uint32_t pclk1Hz = SystemCoreClock >> divShift;

    return (divShift == 0U) ? pclk1Hz : pclk1Hz * 2U;
}

static volatile uint32_t *Pwm_GetCompareRegister(TIM_TypeDef *tim, uint8_t channel)
{
    switch (channel) {
        case 1U: return &tim->CCR1;
        case 2U: return &tim->CCR2;
        case 3U: return &tim->CCR3;
        case 4U: return &tim->CCR4;
        default: break;
    }

    ASSERT(false);  // channel must be 1..4
    return NULL;    // not reached
}
