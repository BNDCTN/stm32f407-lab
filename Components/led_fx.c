/*
 * led_fx.c
 */

#include <stddef.h>
#include "led_fx.h"
#include "fault.h"

void LedFx_Init(LedFx *fx, uint16_t step, uint16_t maxLevel)
{
    ASSERT(fx != NULL);
    ASSERT(step > 0U);
    ASSERT(step <= maxLevel);

    fx->maxLevel = maxLevel;
    fx->step = step;
    LedFx_Reset(fx);
}

void LedFx_Reset(LedFx *fx)
{
    ASSERT(fx != NULL);

    fx->level = 0U;
    fx->direction = LED_FX_BRIGHTENING;
}

uint16_t LedFx_Step(LedFx *fx)
{
    ASSERT(fx != NULL);

    switch (fx->direction) {

        case LED_FX_BRIGHTENING:
            // Written as subtraction so the sum can never overflow
            if (fx->step >= fx->maxLevel - fx->level) {
                fx->level = fx->maxLevel;
                fx->direction = LED_FX_DIMMING;
            } else {
                fx->level += fx->step;
            }
            break;

        case LED_FX_DIMMING:
            if (fx->level <= fx->step) {
                fx->level = 0U;
                fx->direction = LED_FX_BRIGHTENING;
            } else {
                fx->level -= fx->step;
            }
            break;

        default:
            break;
    }

    return fx->level;
}
