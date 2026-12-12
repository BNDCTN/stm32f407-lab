/*
 * rcc.c
 */

#include "rcc.h"
#include "stm32f407xx.h"

void Rcc_EnableClocks(uint32_t ahb1, uint32_t apb1, uint32_t apb2)
{
    RCC->AHB1ENR |= ahb1;
    RCC->APB1ENR |= apb1;
    RCC->APB2ENR |= apb2;

    // STM32F4 errata: the peripheral clock becomes active 2 bus cycles
    // after the enable bit is set, so an access right after it can be lost.
    // Reading the register back is the documented workaround
    // (HAL does the same in every __HAL_RCC_xxx_CLK_ENABLE()).
    (void)RCC->AHB1ENR;
    (void)RCC->APB1ENR;
    (void)RCC->APB2ENR;
}

void Rcc_ResetApb1(uint32_t mask)
{
    RCC->APB1RSTR |= mask;
    RCC->APB1RSTR &= ~mask;
}

uint32_t Rcc_GetPclk1Hz(void)
{
    uint32_t prescalerBits = (RCC->CFGR & RCC_CFGR_PPRE1) >> RCC_CFGR_PPRE1_Pos;

    return SystemCoreClock >> APBPrescTable[prescalerBits];
}
