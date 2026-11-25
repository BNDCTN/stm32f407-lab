/*
 * tick.c
 */

#include "tick.h"
#include "fault.h"
#include "stm32f407xx.h"

static volatile uint32_t ticks = 0U;

void Tick_Init(void)
{
    ticks = 0U;

    // Fails if the reload value does not fit into the 24-bit SysTick counter
    uint32_t error = SysTick_Config(SystemCoreClock / 1000U);
    ASSERT(error == 0U);
}

uint32_t Tick_GetMs(void)
{
    return ticks;   // 32-bit aligned read is atomic on Cortex-M4
}

// Overrides the weak handler from the startup file.
// The module that owns the peripheral also owns its interrupt.
void SysTick_Handler(void)
{
    ticks++;
}

// Overrides the weak HAL implementation, so HAL_Delay() and HAL timeouts
// run on the same counter. Without it they would wait forever, because
// nobody calls HAL_IncTick(). If HAL_Init() is ever called, it reconfigures
// SysTick to the same 1 ms period, which stays compatible.
uint32_t HAL_GetTick(void)
{
    return ticks;
}
