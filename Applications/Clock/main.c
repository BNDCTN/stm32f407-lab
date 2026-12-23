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
#include "font5x7.h"
#include "ssd1306.h"
#include "controls.h"
#include "services/time_service.h"
#include "services/weather_service.h"
#include "services/settings_service.h"
#include "services/history_service.h"
#include "services/alarm_service.h"
#include "services/notification_service.h"
#include "services/timer_service.h"
#include "navigator.h"
#include "pages/clock_page.h"
#include "pages/weather_page.h"
#include "pages/history_page.h"
#include "pages/alarm_page.h"
#include "pages/timer_page.h"
#include "pages/page.h"
#include "wiring.h"

#define UI_TICK_MS          10U
#define STATUS_ICON_X       (CANVAS_WIDTH - 3U - FONT5X7_WIDTH)
#define STATUS_ICON_Y       4U

enum {
    EVENT_SECOND  = 1U << 0,
    EVENT_ENCODER = 1U << 1,
    EVENT_UI_TICK = 1U << 2,
};

static Canvas canvas;
static Ssd1306 display;
static At24c32 storage;

_Static_assert(sizeof(canvas.pixels) == SSD1306_FRAME_SIZE, "the canvas must match the display");
_Static_assert(STATUS_ICON_X > PAGE_STATUS_X, "the icon must stay in the status corner");
_Static_assert(STATUS_ICON_Y + FONT5X7_HEIGHT <= PAGE_STATUS_HEIGHT, "the icon is too low");

static const Page *const pages[] = { &clockPage, &weatherPage, &historyPage, &alarmPage,
                                      &timerPage };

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
static void DrawStatus(Canvas *target);

int main(void)
{
    Board_Init();
    Board_LedInit();
    Wiring_DevicesInit();
    Wiring_SignalInit();
    NotificationService_Init(Wiring_SignalPlay, Wiring_SignalStop);

    At24c32_Init(&storage, Wiring_StorageWriteRead, Wiring_StorageWrite);

    if (!SettingsService_Init(&storage)) {
        ShowError();
    }

    if (!HistoryService_Init(&storage)) {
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

    if (!HistoryService_Update(TimeService_Now(), WeatherService_Latest())) {
        ShowError();
    }

    switch (AlarmService_Update(TimeService_Now())) {
    case ALARM_EVENT_STARTED:
        AlarmPage_OpenRinging();
        break;

    case ALARM_EVENT_FINISHED:
        AlarmPage_CloseRinging();
        break;

    case ALARM_EVENT_NONE:
    default:
        break;
    }

    TimerService_Update();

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
    DrawStatus(&canvas);
    Navigator_Draw(&canvas);

    if (!Ssd1306_Update(&display, canvas.pixels, sizeof(canvas.pixels))) {
        ShowError();
    }
}

static void DrawStatus(Canvas *target)
{
    if (SettingsService_Get()->alarm.enabled) {
        Canvas_DrawString(target, STATUS_ICON_X, STATUS_ICON_Y, FONT5X7_BELL);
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
