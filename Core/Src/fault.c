/*
 * fault.c
 *
 * Failed ASSERTs and Cortex-M fault exceptions.
 *
 * Each fault has its own handler, so the debugger shows which one fired.
 * Unexpected interrupts still go to Default_Handler from the startup file;
 * the IPSR register (or VECTACTIVE in SCB->ICSR) tells which vector it was.
 */

#include "fault.h"
#include "stm32f407xx.h"

// Inspect these in the debugger after a failed ASSERT
// (volatile so the compiler cannot drop the writes before halting)
static const char *volatile assertFile = 0;
static volatile int assertLine = 0;

__attribute__((noreturn))
static void Fault_Halt(void)
{
    __disable_irq();

    // BKPT without a debugger attached would itself cause a HardFault
    if ((CoreDebug->DHCSR & CoreDebug_DHCSR_C_DEBUGEN_Msk) != 0U) {
        __BKPT(0);
    }

    while (1) {
    }
}

void Fault_AssertFailed(const char *file, int line)
{
    assertFile = file;
    assertLine = line;
    Fault_Halt();
}

void NMI_Handler(void)
{
    Fault_Halt();
}

// The cause is in SCB->HFSR and SCB->CFSR,
// the faulting address in SCB->MMFAR / SCB->BFAR
void HardFault_Handler(void)
{
    Fault_Halt();
}

// MemManage, BusFault and UsageFault are disabled after reset and escalate
// to HardFault. Enable them in SCB->SHCSR to get these handlers instead.
void MemManage_Handler(void)
{
    Fault_Halt();
}

void BusFault_Handler(void)
{
    Fault_Halt();
}

void UsageFault_Handler(void)
{
    Fault_Halt();
}
