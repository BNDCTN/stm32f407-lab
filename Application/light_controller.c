/*
 * light_controller.c
 */

#include <stdbool.h>
#include <stdint.h>
#include "light_controller.h"
#include "led_fx.h"
#include "board.h"

// Breathing speed of each LED: level change per update
static const uint16_t breathingStep[BOARD_LED_COUNT] = {
    [BOARD_LED_BLUE]   = 25U,
    [BOARD_LED_RED]    = 30U,
    [BOARD_LED_GREEN]  = 45U,
    [BOARD_LED_ORANGE] = 50U,
};

static LedFx breathing[BOARD_LED_COUNT];
static bool animationEnabled = false;

static void LightController_AllDark(void);

void LightController_Init(void)
{
    for (uint32_t led = 0U; led < BOARD_LED_COUNT; led++) {
        LedFx_Init(&breathing[led], breathingStep[led], BOARD_LED_LEVEL_MAX);
    }

    animationEnabled = false;
    LightController_AllDark();
}

void LightController_OnButtonPress(void)
{
    animationEnabled = !animationEnabled;

    // Both on start and on stop the LEDs begin from dark
    LightController_AllDark();
}

void LightController_Update(void)
{
    if (!animationEnabled) {
        return;
    }

    for (uint32_t led = 0U; led < BOARD_LED_COUNT; led++) {
        Board_LedSetLevel((BoardLed)led, LedFx_Step(&breathing[led]));
    }
}

static void LightController_AllDark(void)
{
    for (uint32_t led = 0U; led < BOARD_LED_COUNT; led++) {
        LedFx_Reset(&breathing[led]);
        Board_LedSetLevel((BoardLed)led, 0U);
    }
}
