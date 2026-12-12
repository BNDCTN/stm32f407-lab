/*
 * main.c - Sandbox
 *
 * Composition root: creates component instances and connects board events
 * to the controller. No decisions are made here.
 *
 * Everything runs from interrupts:
 *   button edge  (EXTI0)   -> debounce -> LightController_OnButtonPress()
 *   encoder A/B  (EXTI9_5) -> decode    -> LightController_OnDimmerTurn()
 *   every 10 ms  (TIM2)    -> LightController_Update()
 * All board events have the same interrupt priority, so one never runs in
 * the middle of another and the controller needs no locking.
 */

#include <stdint.h>
#include "board.h"
#include "tick.h"
#include "button.h"
#include "encoder.h"
#include "light_controller.h"
#include "wiring.h"

#define BUTTON_DEBOUNCE_MS        20U   // quiet time that separates two presses
#define LIGHT_UPDATE_PERIOD_MS    10U
#define PATTERN_LENGTH            100U

static Button userButton;
static Encoder dimmerEncoder;
static uint16_t brightness[PATTERN_LENGTH];

static void OnButtonEdge(void);
static void OnEncoderChange(void);
static void OnLightPeriod(void);

int main(void)
{
    Board_Init();
    Board_LedInit();
    Board_ButtonInit();
    Wiring_DimmerLedInit();
    Wiring_EncoderInit();

    Button_Init(&userButton, BUTTON_DEBOUNCE_MS);
    Encoder_Init(&dimmerEncoder, Wiring_EncoderChannelAIsHigh(),
                 Wiring_EncoderChannelBIsHigh());
    LightController_Init();

    // Events start last: everything they use is initialised by now
    Board_StartPeriodicEvent(LIGHT_UPDATE_PERIOD_MS, OnLightPeriod);
    Board_ButtonEnableEdgeInterrupt(OnButtonEdge);
    Wiring_EncoderEnableInterrupt(OnEncoderChange);

    for (uint16_t i = 0U; i < PATTERN_LENGTH; i++) {
        brightness[i] = i / 10U;
    }

    Board_LedStartPattern(BOARD_LED_GREEN, brightness, PATTERN_LENGTH);

    while (1) {
        // Nothing to do: all work happens in interrupts
    }
}

static void OnButtonEdge(void)
{
    if (Button_OnEdge(&userButton, Tick_GetMs(), Board_ButtonIsPressed())) {
        LightController_OnButtonPress();
    }
}

static void OnEncoderChange(void)
{
    int8_t step = Encoder_Update(&dimmerEncoder, Wiring_EncoderChannelAIsHigh(),
                                 Wiring_EncoderChannelBIsHigh());

    if (step != 0) {
        LightController_OnDimmerTurn(step);
    }
}

static void OnLightPeriod(void)
{
    LightController_Update();
}
