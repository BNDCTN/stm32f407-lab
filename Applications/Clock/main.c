/*
 * main.c - Clock
 *
 * Composition root: connects the display, the clock and the sensor to their
 * wiring and shows the current date and time.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "board.h"
#include "tick.h"
#include "ds3231.h"
#include "ssd1306.h"
#include "bmp280.h"
#include "wiring.h"

#define CHAR_STEP           6U      // 5 pixels of a character + 1 empty
#define SENSOR_PERIOD_S     60U     // how often the pressure and temperature are measured
#define SENSOR_MEASURE_MS   7U      // longest measurement time, datasheet

_Static_assert(SENSOR_PERIOD_S >= 2U, "a measurement takes two seconds: start and read");

enum {
    EVENT_SECOND = 1U << 0,
};

typedef enum {
    SENSOR_WAITING,
    SENSOR_MEASURING,
} SensorState;

static Ssd1306 display;
static Ds3231 clock;
static Bmp280 sensor;
static Ds3231DateTime now;
static Bmp280Data sensorData;
static bool sensorReady = false;
static bool sensorHasData = false;

// EVENT_SECOND at the start: the first screen does not wait for the interrupt
static volatile uint32_t pendingEvents = EVENT_SECOND;

static bool SetTimeIfLost(void);
static bool UpdateSensor(void);
static bool DrawScreen(void);
static void DrawCentered(uint8_t y, const char *text);
static const char *WeekdayName(uint8_t weekday);
static void ShowError(void);
static void OnSecond(void);
static void HandleClockInterrupt(void);

int main(void)
{
    Board_Init();
    Board_LedInit();
    Wiring_DevicesInit();

    Ds3231_Init(&clock, Wiring_ClockRead, Wiring_ClockWrite);

    if (!SetTimeIfLost()) {
        ShowError();
    }

    if (!Ds3231_EnableSquareWave(&clock)) {
        ShowError();
    }

    if (!Ssd1306_Init(&display, Wiring_DisplayWrite)) {
        ShowError();
    }

    Wiring_ClockEnableInterrupt(HandleClockInterrupt);

    while (1) {
        uint32_t events = Board_WaitEvents(&pendingEvents);

        if ((events & EVENT_SECOND) != 0U) {
            OnSecond();
        }
    }
}

static void OnSecond(void)
{
    if (!Ds3231_ReadDateTime(&clock, &now)) {
        ShowError();
        return;
    }

    if (!UpdateSensor()) {
        ShowError();
    }

    if (!DrawScreen()) {
        ShowError();
    }
}

// Returns false if the clock did not answer
static bool SetTimeIfLost(void)
{
    static const Ds3231DateTime initialTime = {
        .day = 14,
        .month = 12,
        .year = 2026,
        .weekday = 1,
        .hours = 12,
        .minutes = 45,
        .seconds = 0
    };

    bool lost;

    if (!Ds3231_IsTimeLost(&clock, &lost)) {
        return false;
    }

    return !lost || Ds3231_SetDateTime(&clock, &initialTime);
}

// Also retries the init: the sensor may be connected later
static bool UpdateSensor(void)
{
    static SensorState state = SENSOR_WAITING;
    static uint32_t secondsLeft = 0U;
    static uint32_t startMs;

    switch (state) {
    case SENSOR_WAITING:
        if (secondsLeft > 0U) {
            secondsLeft--;
            return true;
        }

        if (!sensorReady) {
            sensorReady = Bmp280_Init(&sensor, Wiring_SensorRead, Wiring_SensorWrite);

            if (!sensorReady) {
                return false;
            }
        }

        if (!Bmp280_StartMeasurement(&sensor)) {
            return false;
        }

        startMs = Tick_GetMs();
        secondsLeft = SENSOR_PERIOD_S - 2U;
        state = SENSOR_MEASURING;
        return true;

    case SENSOR_MEASURING:
    default:
        if (Tick_GetMs() - startMs < SENSOR_MEASURE_MS) {
            return true;
        }

        state = SENSOR_WAITING;

        if (!Bmp280_ReadData(&sensor, &sensorData)) {
            return false;
        }

        sensorHasData = true;
        return true;
    }
}

static bool DrawScreen(void)
{
    char date[16];      // "12.12.2026"
    char time[16];      // "21:55:35"
    char weather[32];   // "-12.3C 1013.2hPa"

    snprintf(date, sizeof(date), "%02u.%02u.%04u", now.day, now.month, now.year);
    snprintf(time, sizeof(time), "%02u:%02u:%02u", now.hours, now.minutes, now.seconds);

    Ssd1306_Clear(&display);

    DrawCentered(2, date);
    Ssd1306_DrawStringScaled(&display, 16, 18, time, 2U);
    DrawCentered(38, WeekdayName(now.weekday));

    if (sensorHasData) {
        int32_t tenths = sensorData.temperature / 10;
        uint32_t absTenths = (uint32_t)(tenths < 0 ? -tenths : tenths);

        snprintf(weather, sizeof(weather), "%s%lu.%luC %lu.%luhPa",
                 tenths < 0 ? "-" : "", absTenths / 10U, absTenths % 10U,
                 sensorData.pressure / 100U, sensorData.pressure % 100U / 10U);
        DrawCentered(54, weather);
    }

    return Ssd1306_Update(&display);
}

static void DrawCentered(uint8_t y, const char *text)
{
    uint8_t x = (uint8_t)((SSD1306_WIDTH - strlen(text) * CHAR_STEP) / 2U);

    Ssd1306_DrawString(&display, x, y, text);
}

// The DS3231 only counts 1..7. Here 1 is Monday: the clock must be set the same way
static const char *WeekdayName(uint8_t weekday)
{
    static const char *const names[] = {
        "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday",
    };

    if (weekday < 1U || weekday > 7U) {
        return "?";
    }

    return names[weekday - 1U];
}

// Red LED: the display, the clock or the sensor did not answer (wires, power, address).
// Stays on until reset, so a short failure is visible too
static void ShowError(void)
{
    Board_LedSetLevel(BOARD_LED_RED, BOARD_LED_LEVEL_MAX);
}

static void HandleClockInterrupt(void)
{
    pendingEvents |= EVENT_SECOND;     // safe: all event handlers have one priority
}
