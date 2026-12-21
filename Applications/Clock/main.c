/*
 * main.c - Clock
 *
 * Composition root: connects the services and the screen to the wiring and
 * dispatches the events.
 */

#include <stdbool.h>
#include <stdint.h>
#include "board.h"
#include "tick.h"
#include "ssd1306.h"
#include "controls.h"
#include "services/time_service.h"
#include "services/weather_service.h"
#include "services/settings_service.h"
#include "services/history_service.h"
#include "navigator.h"
#include "pages/clock_page.h"
#include "pages/weather_page.h"
#include "pages/history_page.h"
#include "pages/page.h"
#include "wiring.h"

#define UI_TICK_MS          10U

enum {
    EVENT_SECOND  = 1U << 0,
    EVENT_ENCODER = 1U << 1,
    EVENT_UI_TICK = 1U << 2,
};

static Canvas canvas;
static Ssd1306 display;

_Static_assert(sizeof(canvas.pixels) == SSD1306_FRAME_SIZE, "the canvas must match the display");

static const Page *const pages[] = { &clockPage, &weatherPage, &historyPage };

// EVENT_SECOND at the start: the first screen does not wait for the interrupt
static volatile uint32_t pendingEvents = EVENT_SECOND;

static void OnSecond(void);
static void OnTurn(int32_t steps);
static void OnPress(PressAction press);
static void ShowError(void);
static void HandleClockInterrupt(void);
static void HandleTurn(void);
static void HandleUiTick(void);
static void Render(void);

int main(void)
{
    Board_Init();
    Board_LedInit();
    Wiring_DevicesInit();

    if (!SettingsService_Init(Wiring_StorageWriteRead, Wiring_StorageWrite)) {
        ShowError();
    }

    Navigator_Init(pages, sizeof(pages) / sizeof(pages[0]));

    if (!TimeService_Init(Wiring_ClockRead, Wiring_ClockWrite)) {
        ShowError();
    }

    WeatherService_Init(Wiring_SensorRead, Wiring_SensorWrite);

    if (!Ssd1306_Init(&display, Wiring_DisplayWrite)) {
        ShowError();
    }

    Wiring_ClockEnableInterrupt(HandleClockInterrupt);
    Controls_Init(HandleTurn);
    Board_StartPeriodicEvent(UI_TICK_MS, HandleUiTick);

    while (1) {
        uint32_t events = Board_WaitEvents(&pendingEvents);

        if ((events & EVENT_SECOND) != 0U) {
            OnSecond();
        }

        if ((events & EVENT_ENCODER) != 0U) {
            OnTurn(Controls_TakeSteps());
        }

        if ((events & EVENT_UI_TICK) != 0U) {
            OnPress(Controls_UpdateButton(Tick_GetMs()));
        }
    }
}

static void OnSecond(void)
{
    if (!TimeService_Update()) {
        ShowError();
    }

    if (!WeatherService_Update(Tick_GetMs())) {
        ShowError();
    }

    HistoryService_Update(TimeService_Now(), WeatherService_Latest());

    Render();
}

static void OnTurn(int32_t steps)
{
    if (steps != 0) {
        Navigator_Turn(steps);
        Render();
    }
}

static void OnPress(PressAction press)
{
    Navigator_Press(press);

    if (press != PRESS_NONE) {
        Render();
    }
}

static void Render(void)
{
    Canvas_Clear(&canvas);
    Navigator_Draw(&canvas);

    if (!Ssd1306_Update(&display, canvas.pixels, sizeof(canvas.pixels))) {
        ShowError();
    }
}

// Red LED: a device on the bus did not answer (wires, power, address).
// Stays on until reset, so a short failure is visible too
static void ShowError(void)
{
    Board_LedSetLevel(BOARD_LED_RED, BOARD_LED_LEVEL_MAX);
}

static void HandleClockInterrupt(void)
{
    pendingEvents |= EVENT_SECOND;     // safe: all event handlers have one priority
}

static void HandleTurn(void)
{
    pendingEvents |= EVENT_ENCODER;
}

static void HandleUiTick(void)
{
    pendingEvents |= EVENT_UI_TICK;
}
