/*
 * rcc.h
 *
 * System clock, clock enable, reset and bus frequencies.
 *
 * Arguments are ready-made masks from stm32f407xx.h (RCC_AHB1ENR_GPIOBEN...).
 * Drivers do not enable their own clocks: the code that knows the wiring does
 * (board.c, wiring.c).
 */

#ifndef RCC_H_
#define RCC_H_

#include <stdbool.h>
#include <stdint.h>

// Runs the CPU at 168 MHz from the PLL, fed by HSE (HSE_VALUE must be 8 MHz).
// HCLK 168 MHz, PCLK1 42 MHz, PCLK2 84 MHz. Updates SystemCoreClock.
//   - Call it before Tick_Init() and every driver: they compute their dividers once.
//   - The PLL may already run: a debugger "core reset" does not stop it.
// Returns false if HSE or the PLL did not start in a limited time. The system then runs
// from HSI, 16 MHz, and SystemCoreClock says so.
bool Rcc_StartPll168MHz(void);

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
