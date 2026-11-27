/*
 * exti.h
 *
 * External interrupts (EXTI) from GPIO pins.
 *
 * Hides: the EXTI line number (= pin number), port selection in
 * SYSCFG->EXTICR[line / 4], edge registers, pending flags and which NVIC
 * vector serves the line (EXTI0..4 have their own, 5-9 and 10-15 share one).
 * The interrupt handlers live here and call the registered callback.
 *
 * Contract:
 *   - The caller enables the SYSCFG clock in RCC and configures the pin
 *     as an input (Gpio_Configure) before Exti_Configure().
 *   - One pin per line: PA0 and PB0 both use line 0, only one can be active.
 *   - Lines sharing a vector (5-9, 10-15) share its NVIC priority:
 *     the last configured priority wins.
 *   - The callback runs in interrupt context: keep it short, and use
 *     volatile for data shared with the main loop.
 */

#ifndef EXTI_H_
#define EXTI_H_

#include <stdint.h>
#include "gpio.h"

typedef enum {
    EXTI_EDGE_RISING  = 1U,
    EXTI_EDGE_FALLING = 2U,
    EXTI_EDGE_BOTH    = 3U
} ExtiEdge;

typedef void (*ExtiCallback)(void);

// priority: NVIC priority 0..15, lower number = more urgent
void Exti_Configure(GpioPin pin, ExtiEdge edge, uint32_t priority,
                    ExtiCallback callback);

#endif /* EXTI_H_ */
