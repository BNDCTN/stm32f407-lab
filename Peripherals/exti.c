/*
 * exti.c
 */

#include <stddef.h>
#include "exti.h"
#include "bit_utils.h"
#include "fault.h"
#include "stm32f407xx.h"

#define EXTI_GPIO_LINE_COUNT 16U    // lines 0..15 come from GPIO pins
#define EXTICR_FIELD_BITS    4U     // 4 lines per EXTICR register, 4 bits each
#define GPIO_PORT_STEP       (GPIOB_BASE - GPIOA_BASE)
#define GPIO_PORT_COUNT      9U     // GPIOA..GPIOI on STM32F407

static ExtiCallback callbacks[EXTI_GPIO_LINE_COUNT];

static uint32_t Exti_GetPortIndex(const GPIO_TypeDef *port);
static IRQn_Type Exti_GetIrq(uint32_t line);
static void Exti_HandleLines(uint32_t firstLine, uint32_t lastLine);

void Exti_Configure(GpioPin pin, ExtiEdge edge, uint32_t priority,
                    ExtiCallback callback)
{
    ASSERT(pin.pin < EXTI_GPIO_LINE_COUNT);
    ASSERT(edge >= EXTI_EDGE_RISING && edge <= EXTI_EDGE_BOTH);
    ASSERT(priority < (1UL << __NVIC_PRIO_BITS));
    ASSERT(callback != NULL);

    uint32_t line = pin.pin;        // for GPIO the line number IS the pin number
    uint32_t lineBit = BIT(line);
    IRQn_Type irq = Exti_GetIrq(line);

    // Mask the line while changing it, so no half-configured interrupt fires
    EXTI->IMR &= ~lineBit;
    callbacks[line] = callback;

    // Select the port that drives this line
    uint32_t crIndex = line / 4U;
    uint32_t crShift = (line % 4U) * EXTICR_FIELD_BITS;
    uint32_t cr = SYSCFG->EXTICR[crIndex];
    cr &= ~(0xFUL << crShift);
    cr |= Exti_GetPortIndex(pin.port) << crShift;
    SYSCFG->EXTICR[crIndex] = cr;

    if ((edge & EXTI_EDGE_RISING) != 0U) {
        EXTI->RTSR |= lineBit;
    } else {
        EXTI->RTSR &= ~lineBit;
    }

    if ((edge & EXTI_EDGE_FALLING) != 0U) {
        EXTI->FTSR |= lineBit;
    } else {
        EXTI->FTSR &= ~lineBit;
    }

    // Drop an event that may be pending from before (rc_w1: write 1 to clear)
    EXTI->PR = lineBit;
    NVIC_ClearPendingIRQ(irq);

    NVIC_SetPriority(irq, priority);
    NVIC_EnableIRQ(irq);

    // Unmask last: the line is fully configured now
    EXTI->IMR |= lineBit;
}

// Ports are placed in memory at a fixed step: A=0, B=1, ... (EXTICR encoding)
static uint32_t Exti_GetPortIndex(const GPIO_TypeDef *port)
{
    uintptr_t address = (uintptr_t)port;

    ASSERT(address >= GPIOA_BASE);
    ASSERT((address - GPIOA_BASE) % GPIO_PORT_STEP == 0U);

    uint32_t index = (uint32_t)((address - GPIOA_BASE) / GPIO_PORT_STEP);
    ASSERT(index < GPIO_PORT_COUNT);

    return index;
}

static IRQn_Type Exti_GetIrq(uint32_t line)
{
    switch (line) {
        case 0U: return EXTI0_IRQn;
        case 1U: return EXTI1_IRQn;
        case 2U: return EXTI2_IRQn;
        case 3U: return EXTI3_IRQn;
        case 4U: return EXTI4_IRQn;
        default: break;
    }

    return (line <= 9U) ? EXTI9_5_IRQn : EXTI15_10_IRQn;
}

// Serves every pending line of one vector.
// The flag is cleared BEFORE the callback: an edge that arrives while the
// callback runs sets it again and is not lost.
static void Exti_HandleLines(uint32_t firstLine, uint32_t lastLine)
{
    uint32_t pending = EXTI->PR & EXTI->IMR;

    for (uint32_t line = firstLine; line <= lastLine; line++) {
        uint32_t lineBit = BIT(line);

        if ((pending & lineBit) != 0U) {
            EXTI->PR = lineBit;     // rc_w1: clears only this line

            if (callbacks[line] != NULL) {
                callbacks[line]();
            }
        }
    }
}

// Vector names must match the startup file exactly,
// otherwise the interrupt silently goes to Default_Handler

void EXTI0_IRQHandler(void)     { Exti_HandleLines(0U, 0U); }
void EXTI1_IRQHandler(void)     { Exti_HandleLines(1U, 1U); }
void EXTI2_IRQHandler(void)     { Exti_HandleLines(2U, 2U); }
void EXTI3_IRQHandler(void)     { Exti_HandleLines(3U, 3U); }
void EXTI4_IRQHandler(void)     { Exti_HandleLines(4U, 4U); }
void EXTI9_5_IRQHandler(void)   { Exti_HandleLines(5U, 9U); }
void EXTI15_10_IRQHandler(void) { Exti_HandleLines(10U, 15U); }
