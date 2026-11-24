/*
 * led.c
 *
 *  Created on: 24 лист. 2026 р.
 *      Author: srhii
 */

#include <stdint.h>
#include <stdbool.h>
#include "stm32f407xx.h"
#include "led.h"

#define LED_MAX_BRIGHTNESS 999U
#define LED_COUNT          2U

typedef enum {
    LED_OFF,
    LED_BRIGHTENING,
    LED_DIMMING
} LedMode;

typedef struct {
    volatile uint32_t *ccr;
    LedMode mode;
    uint16_t step;
    uint16_t maxBrightness;
} Led;

// Private module state
static Led leds[LED_COUNT] = {
    {
        .ccr = &TIM4->CCR1,  // PD12 - Green
        .mode = LED_OFF,
        .step = 25,
        .maxBrightness = LED_MAX_BRIGHTNESS
    },
    {
        .ccr = &TIM4->CCR2,  // PD13 - Orange
        .mode = LED_OFF,
        .step = 50,
        .maxBrightness = LED_MAX_BRIGHTNESS
    }
};

static bool animationEnabled = false;

// Private functions
static void Led_Update(Led *led);

// Public functions

void Led_Init(void)
{
    animationEnabled = false;

    for (uint32_t i = 0; i < LED_COUNT; i++) {
        leds[i].mode = LED_OFF;
        *leds[i].ccr = 0;
    }
}

void Led_Toggle(void)
{
    animationEnabled = !animationEnabled;

    for (uint32_t i = 0; i < LED_COUNT; i++) {
        leds[i].mode = animationEnabled
            ? LED_BRIGHTENING
            : LED_OFF;
    }

    if (!animationEnabled) {
        for (uint32_t i = 0; i < LED_COUNT; i++) {
            *leds[i].ccr = 0;
        }
    }
}

void Led_UpdateAll(void)
{
    if (!animationEnabled) {
        return;
    }

    for (uint32_t i = 0; i < LED_COUNT; i++) {
        Led_Update(&leds[i]);
    }
}

// Private implementation

static void Led_Update(Led *led)
{
    uint32_t current = *led->ccr;

    switch (led->mode) {

        case LED_OFF:
            *led->ccr = 0;
            break;

        case LED_BRIGHTENING:
            if (current >= led->maxBrightness ||
                led->step >= led->maxBrightness - current) {

                *led->ccr = led->maxBrightness;
                led->mode = LED_DIMMING;

            } else {
                *led->ccr = current + led->step;
            }
            break;

        case LED_DIMMING:
            if (current <= led->step) {
                *led->ccr = 0;
                led->mode = LED_BRIGHTENING;
            } else {
                *led->ccr = current - led->step;
            }
            break;

        default:
            break;
    }
}
