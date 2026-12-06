/*
 * light_controller.c
 */

#include <stdbool.h>
#include <stdint.h>
#include "light_controller.h"
#include "led_fx.h"
#include "board.h"

typedef struct {
    BoardLed led;
    uint16_t step;      // breathing speed: level change per update
} BreathingLed;

// LEDs of the breathing animation (the button turns it on and off)
static const BreathingLed breathingLeds[] = {
    { BOARD_LED_BLUE,   25U },
    { BOARD_LED_RED,    30U },
    { BOARD_LED_GREEN,  45U },
    { BOARD_LED_ORANGE, 50U },
};

#define BREATHING_LED_COUNT (sizeof(breathingLeds) / sizeof(breathingLeds[0]))

// LED with a steady, user-set brightness: not part of the animation
#define DIMMER_LED            BOARD_LED_EXTERNAL
#define DIMMER_DEFAULT_LEVEL  500U
#define DIMMER_LEVEL_PER_STEP 50U   // 20 encoder steps from dark to full

static LedFx breathing[BREATHING_LED_COUNT];
static bool animationEnabled = false;
static uint16_t dimmerLevel = DIMMER_DEFAULT_LEVEL;

static void LightController_BreathingDark(void);

void LightController_Init(void)
{
    for (uint32_t i = 0U; i < BREATHING_LED_COUNT; i++) {
        LedFx_Init(&breathing[i], breathingLeds[i].step, BOARD_LED_LEVEL_MAX);
    }

    animationEnabled = false;
    LightController_BreathingDark();

    dimmerLevel = DIMMER_DEFAULT_LEVEL;
    Board_LedSetLevel(DIMMER_LED, dimmerLevel);
}

void LightController_OnButtonPress(void)
{
    animationEnabled = !animationEnabled;

    // Both on start and on stop the LEDs begin from dark
    LightController_BreathingDark();
}

void LightController_OnDimmerTurn(int32_t steps)
{
    int32_t level = (int32_t)dimmerLevel + steps * (int32_t)DIMMER_LEVEL_PER_STEP;

    if (level < 0) {
        level = 0;
    } else if (level > (int32_t)BOARD_LED_LEVEL_MAX) {
        level = (int32_t)BOARD_LED_LEVEL_MAX;
    }

    dimmerLevel = (uint16_t)level;
    Board_LedSetLevel(DIMMER_LED, dimmerLevel);
}

void LightController_Update(void)
{
    if (!animationEnabled) {
        return;
    }

    for (uint32_t i = 0U; i < BREATHING_LED_COUNT; i++) {
        Board_LedSetLevel(breathingLeds[i].led, LedFx_Step(&breathing[i]));
    }
}

static void LightController_BreathingDark(void)
{
    for (uint32_t i = 0U; i < BREATHING_LED_COUNT; i++) {
        LedFx_Reset(&breathing[i]);
        Board_LedSetLevel(breathingLeds[i].led, 0U);
    }
}
