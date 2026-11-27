/*
 * main.c
 *
 * Composition root: creates component instances and connects board events
 * to the controller. No decisions are made here.
 *
 * Everything runs from interrupts:
 *   button edge (EXTI)  -> debounce -> LightController_OnButtonPress()
 *   every 10 ms (TIM2)  -> LightController_Update()
 * Both board events have the same interrupt priority, so one never runs in
 * the middle of the other and the controller needs no locking.
 */

#include <stdint.h>
#include "board.h"
#include "tick.h"
#include "button.h"
#include "light_controller.h"

#define BUTTON_DEBOUNCE_MS        20U   // quiet time that separates two presses
#define LIGHT_UPDATE_PERIOD_MS    10U

static Button userButton;

static void OnButtonEdge(void)
{
    if (Button_OnEdge(&userButton, Tick_GetMs(), Board_ButtonIsPressed())) {
        LightController_OnButtonPress();
    }
}

static void OnLightPeriod(void)
{
    LightController_Update();
}

int main(void)
{
    Board_Init();
    Button_Init(&userButton, BUTTON_DEBOUNCE_MS);
    LightController_Init();

    // Events start last: everything they use is initialised by now
    Board_StartPeriodicEvent(LIGHT_UPDATE_PERIOD_MS, OnLightPeriod);
    Board_ButtonEnableEdgeInterrupt(OnButtonEdge);

    while (1) {
        // Nothing to do: all work happens in interrupts
    }
}
