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
#include "ds3231.h"
#include "ssd1306.h"
#include "bmp280.h"
#include "wiring.h"

#define CHAR_STEP           6U      // 5 pixels of a character + 1 empty
#define SENSOR_PERIOD_S     60U     // how often the pressure and temperature are measured

_Static_assert(SENSOR_PERIOD_S >= 2U, "a measurement takes two seconds: start and read");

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

static bool SetTimeIfLost(void);
static bool UpdateSensor(void);
static bool DrawScreen(void);
static const char *WeekdayName(uint8_t weekday);
static void ShowError(void);
static void HandleClockInterrupt(void);

// Set by the interrupt once a second, cleared by Board_SleepUntil().
// true at the start: the first screen does not wait for the interrupt
static volatile bool refreshRequested = true;

int main(void)
{
    Board_Init();
    Board_LedInit();
    Wiring_DevicesInit();

    Ds3231_Init(&clock, Wiring_ClockRead, Wiring_ClockWrite);
    sensorReady = Bmp280_Init(&sensor, Wiring_SensorRead, Wiring_SensorWrite);

    if (!sensorReady) {
        ShowError();
    }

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
        Board_SleepUntil(&refreshRequested);

        if (!Ds3231_ReadDateTime(&clock, &now)) {
            ShowError();
            continue;
        }

        if (sensorReady && !UpdateSensor()) {
            ShowError();
        }

        if (!DrawScreen()) {
            ShowError();
        }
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
        .seconds = 00
    };

    bool lost;

    if (!Ds3231_IsTimeLost(&clock, &lost)) {
        return false;
    }

    return !lost || Ds3231_SetDateTime(&clock, &initialTime);
}

// A measurement takes < 7 ms: the one started on the previous second is ready
static bool UpdateSensor(void)
{
    static SensorState state = SENSOR_WAITING;
    static uint32_t secondsLeft = 0U;

    switch (state) {
    case SENSOR_WAITING:
        if (secondsLeft > 0U) {
            secondsLeft--;
            return true;
        }

        secondsLeft = SENSOR_PERIOD_S - 2U;
        state = SENSOR_MEASURING;
        return Bmp280_StartMeasurement(&sensor);

    case SENSOR_MEASURING:
    default:
        state = SENSOR_WAITING;
        return Bmp280_ReadData(&sensor, &sensorData);
    }
}

static bool DrawScreen(void)
{
    char date[16];      // "12.12.2026"
    char time[16];      // "21:55:35"
    const char *weekday = WeekdayName(now.weekday);

    snprintf(date, sizeof(date), "%02u.%02u.%04u", now.day, now.month, now.year);
    snprintf(time, sizeof(time), "%02u:%02u:%02u", now.hours, now.minutes, now.seconds);

    uint8_t weekdayX = (uint8_t)((SSD1306_WIDTH - strlen(weekday) * CHAR_STEP) / 2U);

    Ssd1306_Clear(&display);

    Ssd1306_DrawString(&display, 34, 5, date);
    Ssd1306_DrawStringScaled(&display, 16, 24, time, 2U);
    Ssd1306_DrawString(&display, weekdayX, 50, weekday);

    return Ssd1306_Update(&display);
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
    refreshRequested = true;
}
