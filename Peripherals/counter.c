/*
 * counter.c
 */

#include "counter.h"
#include "timer.h"
#include "fault.h"

void Counter_Init(TIM_TypeDef *tim, uint32_t tickHz)
{
    ASSERT(tim == TIM2 || tim == TIM5);

    tim->CR1 &= ~TIM_CR1_CEN;
    tim->ARR = UINT32_MAX;
    
    Timer_SetTickHz(tim, tickHz);
}

void Counter_Start(TIM_TypeDef *tim)
{
    tim->CR1 |= TIM_CR1_CEN;
}

void Counter_Stop(TIM_TypeDef *tim)
{
    tim->CR1 &= ~TIM_CR1_CEN;
}

void Counter_Reset(TIM_TypeDef *tim)
{
    tim->CR1 &= ~TIM_CR1_CEN;
    tim->CNT = 0U;
}

uint32_t Counter_Read(const TIM_TypeDef *tim)
{
    return tim->CNT;
}
