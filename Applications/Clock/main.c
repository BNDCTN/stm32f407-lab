/*
 * main.c - Clock
 *
 * Composition root: connects the display to its wiring and draws the screen.
 * The date and time are constants for now.
 */

#include <stdbool.h>
#include "board.h"
#include "ssd1306.h"
#include "wiring.h"

static Ssd1306 display;

static bool DrawScreen(void);
static void ShowDisplayError(void);

int main(void)
{
    Board_Init();
    Wiring_DisplayInit();

    if (!Ssd1306_Init(&display, Wiring_DisplayWrite) || !DrawScreen()) {
        ShowDisplayError();
    }

    while (1) {

    }
}

static bool DrawScreen(void)
{
    Ssd1306_Clear(&display);

    Ssd1306_DrawString(&display, 34, 5, "12.12.2026");
    Ssd1306_DrawStringScaled(&display, 16, 24, "21:55:35", 2U);
    Ssd1306_DrawString(&display, 40, 50, "Saturday");

    return Ssd1306_Update(&display);
}

// Red LED: the display does not answer (wires, power, address)
static void ShowDisplayError(void)
{
    Board_LedInit();
    Board_LedSetLevel(BOARD_LED_RED, BOARD_LED_LEVEL_MAX);
}
