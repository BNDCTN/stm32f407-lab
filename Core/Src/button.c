/*
 * button.c
 *
 *  Created on: 24 лист. 2026 р.
 *      Author: srhii
 */

#include "button.h"
#include "stm32f407xx.h"

#define BUTTON_DEBOUNCE_MS 10U

static volatile bool interruptPending = false;

static bool stablePressed = false;
static bool lastRawPressed = false;
static bool pressEvent = false;

static uint8_t stableCount = 0;

void Button_Init(void)
{
    interruptPending = false;
    stablePressed = false;
    lastRawPressed = false;
    pressEvent = false;
    stableCount = 0;
}

void Button_OnInterrupt(void)
{
    interruptPending = true;
}

void Button_Update(void)
{
    bool rawPressed =
        (GPIOA->IDR & GPIO_IDR_ID0) != 0U;

    if (interruptPending) {
        interruptPending = false;
        lastRawPressed = rawPressed;
        stableCount = 0;
    }

    if (rawPressed != lastRawPressed) {
        lastRawPressed = rawPressed;
        stableCount = 0;
    }

    if (rawPressed == stablePressed) {
        stableCount = 0;
        return;
    }

    if (stableCount < BUTTON_DEBOUNCE_MS) {
        stableCount++;
    }

    if (stableCount >= BUTTON_DEBOUNCE_MS) {
        stablePressed = rawPressed;
        stableCount = 0;

        if (stablePressed) {
            pressEvent = true;
        }
    }
}

bool Button_WasPressed(void)
{
    bool event = pressEvent;
    pressEvent = false;
    return event;
}
