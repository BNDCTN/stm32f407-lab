/*
 * main.c - MediaViewer
 *
 * Composition root. For now it shows a full-screen image.
 *
 * GREEN LED - the frame was sent, RED - sending failed, ORANGE - the CPU runs at
 * 16 MHz because the PLL did not start.
 */

#include <stdbool.h>
#include <stdint.h>
#include "board.h"
#include "st7789.h"
#include "tick.h"
#include "wiring.h"
#include "images/back4blood.h"

#define FRAME_PERIOD_MS 2000U
#define LED_LEVEL       (BOARD_LED_LEVEL_MAX / 10U)

// The panel shows 280 of the 320 rows of the controller memory, starting here
#define VISIBLE_TOP     20U

enum {
    EVENT_FRAME = 1U << 0,
};

static volatile uint32_t pendingEvents = EVENT_FRAME;

static St7789 display;
static volatile uint32_t frameMs;   // for the debugger

static bool DrawPicture(void);
static void ShowStatus(bool ok);
static void OnFramePeriod(void);

int main(void)
{
    static const St7789Port displayPort = {
        .writeCommand = Wiring_DisplayWriteCommand,
        .writeData = Wiring_DisplayWriteData,
        .setReset = Wiring_DisplaySetReset,
        .delayMs = Board_WaitMs,
    };

    bool maxClock = Board_StartMaxClock();

    Board_Init();
    Board_LedInit();
    Board_LedSetLevel(BOARD_LED_ORANGE, maxClock ? 0U : LED_LEVEL);
    Wiring_DisplayInit();

    if (!St7789_Init(&display, &displayPort)) {
        ShowStatus(false);
        while (1) {
        }
    }

    Board_StartPeriodicEvent(FRAME_PERIOD_MS, OnFramePeriod);

    while (1) {
        (void)Board_WaitEvents(&pendingEvents);

        ShowStatus(DrawPicture());
        Wiring_DisplaySetBacklight(true);   // after the first frame: no random pixels
    }
}

static bool DrawPicture(void)
{
    uint32_t startMs = Tick_GetMs();
    bool ok = St7789_DrawImage(&display, 0U, VISIBLE_TOP, IMAGE_BACK4BLOOD_WIDTH,
                               IMAGE_BACK4BLOOD_HEIGHT, image_back4blood, IMAGE_BACK4BLOOD_SIZE);

    frameMs = Tick_GetMs() - startMs;

    return ok;
}

static void ShowStatus(bool ok)
{
    Board_LedSetLevel(BOARD_LED_GREEN, ok ? LED_LEVEL : 0U);
    Board_LedSetLevel(BOARD_LED_RED, ok ? 0U : LED_LEVEL);
}

static void OnFramePeriod(void)
{
    pendingEvents |= EVENT_FRAME;
}
