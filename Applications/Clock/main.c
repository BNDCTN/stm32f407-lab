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
#include "services/stopwatch_service.h"
#include "navigator.h"
#include "pages/clock_page.h"
#include "pages/weather_page.h"
#include "pages/history_page.h"
#include "pages/alarm_page.h"
#include "pages/timer_page.h"
#include "pages/stopwatch_page.h"
#include "pages/page.h"
#include "wiring.h"

#define UI_TICK_MS          10U
#define STOPWATCH_REDRAW_TICKS  10U     // every 100 ms: the tenths of a second
#define STATUS_MARGIN       3U
#define STATUS_ICON_GAP     3U
#define STATUS_ICON_STEP    (FONT5X7_WIDTH + STATUS_ICON_GAP)
#define STATUS_ICON_Y       4U
#define ALARM_ICON_X        (CANVAS_WIDTH - STATUS_MARGIN - FONT5X7_WIDTH)

enum {
    EVENT_SECOND  = 1U << 0,
    EVENT_ENCODER = 1U << 1,
    EVENT_UI_TICK = 1U << 2,
};

static Canvas canvas;
static Ssd1306 display;
static At24c32 storage;

_Static_assert(sizeof(canvas.pixels) == SSD1306_FRAME_SIZE, "the canvas must match the display");
_Static_assert(STATUS_MARGIN + STATUS_ICON_STEP + FONT5X7_WIDTH <= PAGE_STATUS_WIDTH,
               "two icons must fit in the left corner");
_Static_assert(ALARM_ICON_X >= CANVAS_WIDTH - PAGE_STATUS_WIDTH,
               "the alarm icon must stay in the right corner");
_Static_assert(STATUS_ICON_Y + FONT5X7_HEIGHT <= PAGE_STATUS_HEIGHT, "the icon is too low");

static const Page *const pages[] = { &clockPage, &weatherPage, &historyPage, &alarmPage,
                                      &timerPage, &stopwatchPage };

// EVENT_SECOND at the start: the first screen does not wait for the interrupt
static volatile uint32_t pendingEvents = EVENT_SECOND;
static volatile uint32_t pendingSeconds = 0U;

static void OnSecond(void);
static void OnTurn(int32_t steps);
static void OnPress(PressAction press);
static void OnUiTick(void);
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
    Wiring_StopwatchInit();
    StopwatchService_Init(Wiring_StopwatchStart, Wiring_StopwatchStop, Wiring_StopwatchReset,
                          Wiring_StopwatchReadMs);

    At24c32_Init(&storage, Wiring_StorageWriteRead, Wiring_StorageWrite, Tick_GetMs);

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
            OnUiTick();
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

    bool timerWasFinished = TimerService_State() == TIMER_STATE_FINISHED;

    TimerService_Update(Board_TakeCount(&pendingSeconds));

    if (!timerWasFinished && TimerService_State() == TIMER_STATE_FINISHED) {
        TimerPage_OpenFinished();
    }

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

static void OnUiTick(void)
{
    static uint32_t ticksSinceRedraw = 0U;

    OnPress(Controls_UpdateButton(Tick_GetMs()));

    ticksSinceRedraw++;

    if (ticksSinceRedraw < STOPWATCH_REDRAW_TICKS) {
        return;
    }

    ticksSinceRedraw = 0U;

    if (Navigator_IsActive(&stopwatchPage) &&
        StopwatchService_State() == STOPWATCH_STATE_RUNNING) {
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

// Left corner: what is counting now. Right corner: the alarm is on
static void DrawStatus(Canvas *target)
{
    uint8_t x = STATUS_MARGIN;
    TimerState timer = TimerService_State();

    if (timer == TIMER_STATE_STARTING || timer == TIMER_STATE_RUNNING) {
        Canvas_DrawString(target, x, STATUS_ICON_Y, FONT5X7_HOURGLASS);
        x = (uint8_t)(x + STATUS_ICON_STEP);
    }

    if (StopwatchService_State() == STOPWATCH_STATE_RUNNING) {
        Canvas_DrawString(target, x, STATUS_ICON_Y, FONT5X7_STOPWATCH);
    }

    if (SettingsService_Get()->alarm.enabled) {
        Canvas_DrawString(target, ALARM_ICON_X, STATUS_ICON_Y, FONT5X7_BELL);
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
    pendingSeconds++;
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
