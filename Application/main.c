/*
 * main.c
 *
 * Composition root: creates component instances, connects inputs to the
 * controller and runs a cooperative main loop. No decisions are made here.
 */

#include <stdint.h>
#include "board.h"
#include "tick.h"
#include "button.h"
#include "light_controller.h"

// Debounce time = BUTTON_PERIOD_MS * BUTTON_DEBOUNCE_SAMPLES = 10 ms
#define BUTTON_PERIOD_MS          1U
#define BUTTON_DEBOUNCE_SAMPLES   10U

#define LIGHT_UPDATE_PERIOD_MS    10U

static Button userButton;

int main(void)
{
    Board_Init();
    Button_Init(&userButton, BUTTON_DEBOUNCE_SAMPLES);
    LightController_Init();

    uint32_t lastButtonTick = Tick_GetMs();
    uint32_t lastLightTick = Tick_GetMs();

    while (1) {
        uint32_t now = Tick_GetMs();

        // Advancing by the period (not "= now") keeps a steady rate:
        // missed periods are caught up on the next iterations
        if ((uint32_t)(now - lastButtonTick) >= BUTTON_PERIOD_MS) {
            lastButtonTick += BUTTON_PERIOD_MS;
            Button_Update(&userButton, Board_ButtonIsPressed());
        }

        if (Button_WasPressed(&userButton)) {
            LightController_OnButtonPress();
        }

        if ((uint32_t)(now - lastLightTick) >= LIGHT_UPDATE_PERIOD_MS) {
            lastLightTick += LIGHT_UPDATE_PERIOD_MS;
            LightController_Update();
        }
    }
}
