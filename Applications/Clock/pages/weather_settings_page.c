/*
 * weather_settings_page.c - Clock
 */

#include <stddef.h>
#include <stdio.h>
#include "weather_settings_page.h"
#include "confirm_page.h"
#include "fault.h"
#include "navigator.h"
#include "page.h"
#include "services/settings_service.h"

#define TITLE_Y         4U
#define ROW_X           4U
#define ROW_WIDTH       120U
#define ROW_HEIGHT      13U
#define ROW_PADDING     3U

#define ALTITUDE_STEP   10
#define ALTITUDE_MAX    3000

typedef enum {
    FIELD_UNIT,
    FIELD_ALTITUDE,
    FIELD_COUNT,
} Field;

static const uint8_t rowY[FIELD_COUNT] = {
    [FIELD_UNIT]     = 22,
    [FIELD_ALTITUDE] = 40,
};

static Settings draft;
static Field field;

static void WeatherSettingsPage_Draw(Canvas *canvas);
static void WeatherSettingsPage_DrawRow(Canvas *canvas, Field row,
                                        const char *label, const char *value);
static void WeatherSettingsPage_Turn(int32_t steps);
static void WeatherSettingsPage_Next(void);
static void WeatherSettingsPage_Finish(bool confirmed);
static uint16_t WeatherSettingsPage_ChangeAltitude(uint16_t altitude, int32_t steps);

static const Page weatherSettingsPage = {
    .draw = WeatherSettingsPage_Draw,
    .turn = WeatherSettingsPage_Turn,
    .primaryAction = WeatherSettingsPage_Next,
    .secondaryAction = Navigator_Close,
};

void WeatherSettingsPage_Open(void)
{
    draft = *SettingsService_Get();
    field = FIELD_UNIT;

    Navigator_Open(&weatherSettingsPage);
}

static void WeatherSettingsPage_Draw(Canvas *canvas)
{
    ASSERT(canvas != NULL);

    const char *unit = draft.pressureUnit == PRESSURE_UNIT_MMHG ? "mmHg" : "hPa";
    char altitude[8];       // "3000 m"

    snprintf(altitude, sizeof(altitude), "%u m", draft.altitude);

    Canvas_DrawStringCentered(canvas, TITLE_Y, "WEATHER SETTINGS", 1U);
    WeatherSettingsPage_DrawRow(canvas, FIELD_UNIT, "PRESSURE", unit);
    WeatherSettingsPage_DrawRow(canvas, FIELD_ALTITUDE, "ALTITUDE", altitude);

    Canvas_InvertRect(canvas, ROW_X, rowY[field], ROW_WIDTH, ROW_HEIGHT);
}

// The label is on the left, the value on the right
static void WeatherSettingsPage_DrawRow(Canvas *canvas, Field row,
                                        const char *label, const char *value)
{
    uint8_t y = (uint8_t)(rowY[row] + ROW_PADDING);
    uint32_t valueX = ROW_X + ROW_WIDTH - ROW_PADDING - Canvas_StringWidth(value, 1U);

    Canvas_DrawString(canvas, ROW_X + ROW_PADDING, y, label);
    Canvas_DrawString(canvas, (uint8_t)valueX, y, value);
}

static void WeatherSettingsPage_Turn(int32_t steps)
{
    switch (field) {
    case FIELD_UNIT:
        draft.pressureUnit = steps > 0 ? PRESSURE_UNIT_MMHG : PRESSURE_UNIT_HPA;
        break;

    case FIELD_ALTITUDE:
        draft.altitude = WeatherSettingsPage_ChangeAltitude(draft.altitude, steps);
        break;

    default:
        break;
    }
}

static void WeatherSettingsPage_Next(void)
{
    if (field < FIELD_COUNT - 1) {
        field++;
        return;
    }

    ConfirmPage_Open("SAVE CHANGES?", WeatherSettingsPage_Finish);
}

static void WeatherSettingsPage_Finish(bool confirmed)
{
    // Stays open if the storage did not answer: the user can try again
    if (confirmed && !SettingsService_Save(&draft)) {
        return;
    }

    Navigator_Close();
}

static uint16_t WeatherSettingsPage_ChangeAltitude(uint16_t altitude, int32_t steps)
{
    int32_t changed = altitude + steps * ALTITUDE_STEP;

    if (changed < 0) {
        return 0U;
    }

    return changed > ALTITUDE_MAX ? ALTITUDE_MAX : (uint16_t)changed;
}
