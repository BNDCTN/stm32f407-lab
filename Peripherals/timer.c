/*
 * timer.c
 */

#include <stdbool.h>
#include <stddef.h>
#include "timer.h"
#include "rcc.h"
#include "fault.h"

#define TIMER_COUNT_HZ      10000U  // counter runs at 0.1 ms per tick
#define TICKS_PER_MS        (TIMER_COUNT_HZ / 1000U)
#define COUNTER_MAX_TICKS   65536U  // 16-bit ARR (TIM3/TIM4), divider = PSC + 1
#define PSC_MAX_DIVIDER     65536U  // PSC is 16-bit

typedef enum {
    TIMER_INDEX_TIM2,
    TIMER_INDEX_TIM3,
    TIMER_INDEX_TIM4,
    TIMER_INDEX_TIM5,
    TIMER_INDEX_COUNT
} TimerIndex;

static TimerCallback callbacks[TIMER_INDEX_COUNT];

static TimerIndex Timer_GetIndex(const TIM_TypeDef *tim);
static IRQn_Type Timer_GetIrq(TimerIndex index);
static void Timer_HandleUpdate(TIM_TypeDef *tim, TimerIndex index);

uint32_t Timer_GetApb1ClockHz(void)
{
    // Timer clock = PCLK1 if the APB1 prescaler is 1, otherwise 2 * PCLK1
    // (RM0090, clock tree). SystemCoreClock is HCLK, the prescaler input.
    uint32_t pclk1Hz = Rcc_GetPclk1Hz();

    return (pclk1Hz == SystemCoreClock) ? pclk1Hz : pclk1Hz * 2U;
}

void Timer_StartPeriodic(TIM_TypeDef *tim, uint32_t periodMs, uint32_t priority,
                         TimerCallback callback)
{
    TimerIndex index = Timer_GetIndex(tim);
    IRQn_Type irq = Timer_GetIrq(index);

    ASSERT(periodMs > 0U);
    ASSERT(periodMs <= COUNTER_MAX_TICKS / TICKS_PER_MS);
    ASSERT(priority < (1UL << __NVIC_PRIO_BITS));
    ASSERT(callback != NULL);

    tim->CR1 &= ~TIM_CR1_CEN;
    tim->DIER &= ~TIM_DIER_UIE;
    callbacks[index] = callback;

    tim->ARR = periodMs * TICKS_PER_MS - 1U;

    Timer_SetTickHz(tim, TIMER_COUNT_HZ);

    NVIC_ClearPendingIRQ(irq);
    NVIC_SetPriority(irq, priority);
    NVIC_EnableIRQ(irq);

    tim->DIER |= TIM_DIER_UIE;
    tim->CR1 |= TIM_CR1_CEN;
}

void Timer_SetTickHz(TIM_TypeDef *tim, uint32_t tickHz)
{
    ASSERT(tickHz > 0U);

    uint32_t divider = Timer_GetApb1ClockHz() / tickHz;
    ASSERT(divider >= 1U && divider <= PSC_MAX_DIVIDER);

    tim->PSC = divider - 1U;

    // PSC is buffered: only an update event loads it. UG also sets UIF,
    // which would fire the interrupt at once, so the flag is dropped (rc_w0).
    tim->EGR = TIM_EGR_UG;
    tim->SR = ~TIM_SR_UIF;
}

static TimerIndex Timer_GetIndex(const TIM_TypeDef *tim)
{
    if (tim == TIM2) { return TIMER_INDEX_TIM2; }
    if (tim == TIM3) { return TIMER_INDEX_TIM3; }
    if (tim == TIM4) { return TIMER_INDEX_TIM4; }
    if (tim == TIM5) { return TIMER_INDEX_TIM5; }

    ASSERT(false);  // only TIM2..TIM5 are supported
    return TIMER_INDEX_COUNT;   // not reached
}

static IRQn_Type Timer_GetIrq(TimerIndex index)
{
    static const IRQn_Type irqs[TIMER_INDEX_COUNT] = {
        [TIMER_INDEX_TIM2] = TIM2_IRQn,
        [TIMER_INDEX_TIM3] = TIM3_IRQn,
        [TIMER_INDEX_TIM4] = TIM4_IRQn,
        [TIMER_INDEX_TIM5] = TIM5_IRQn,
    };

    return irqs[index];
}

// The flag is cleared BEFORE the callback (rc_w0: write 0 to clear,
// so "= ~flag" leaves every other flag untouched)
static void Timer_HandleUpdate(TIM_TypeDef *tim, TimerIndex index)
{
    if ((tim->SR & TIM_SR_UIF) == 0U || (tim->DIER & TIM_DIER_UIE) == 0U) {
        return;
    }

    tim->SR = ~TIM_SR_UIF;

    if (callbacks[index] != NULL) {
        callbacks[index]();
    }
}

// Vector names must match the startup file exactly,
// otherwise the interrupt silently goes to Default_Handler

void TIM2_IRQHandler(void) { Timer_HandleUpdate(TIM2, TIMER_INDEX_TIM2); }
void TIM3_IRQHandler(void) { Timer_HandleUpdate(TIM3, TIMER_INDEX_TIM3); }
void TIM4_IRQHandler(void) { Timer_HandleUpdate(TIM4, TIMER_INDEX_TIM4); }
void TIM5_IRQHandler(void) { Timer_HandleUpdate(TIM5, TIMER_INDEX_TIM5); }
