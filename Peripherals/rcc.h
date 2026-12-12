/*
 * rcc.h
 *
 * Clock enable, reset and bus frequencies.
 *
 * Arguments are ready-made masks from stm32f407xx.h (RCC_AHB1ENR_GPIOBEN...).
 * Drivers do not enable their own clocks: the code that knows the wiring does
 * (board.c, wiring.c).
 */

#ifndef RCC_H_
#define RCC_H_

#include <stdint.h>

// Arguments: bits to add to AHB1ENR, APB1ENR and APB2ENR (0 = nothing).
// The peripherals can be used right after the call.
void Rcc_EnableClocks(uint32_t ahb1, uint32_t apb1, uint32_t apb2);

// Returns APB1 peripherals to their documented reset state, whatever ran
// before. A debugger "core reset" restarts the CPU but not the peripherals.
// mask: RCC_APB1RSTR_xxx bits. Works with the peripheral clocks off.
void Rcc_ResetApb1(uint32_t mask);

// PCLK1: clock of the APB1 peripherals (I2C, USART2, SPI2...).
// APB1 timers run from a different clock: see Timer_GetApb1ClockHz().
// Relies on SystemCoreClock being up to date.
uint32_t Rcc_GetPclk1Hz(void);

#endif /* RCC_H_ */
