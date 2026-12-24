/*
 * alarm_page.c - Clock
 */

#include <stddef.h>
#include "alarm_page.h"
#include "alarm_settings_page.h"
#include "fault.h"
#include "navigator.h"
#include "services/alarm_service.h"
#include "services/settings_service.h"
#include "services/time_service.h"
#include "views/big_time_view.h"

#define STATUS_Y    52U

static void AlarmPage_Draw(Canvas *canvas);
static void AlarmPage_Toggle(void);
static void AlarmPage_DrawRinging(Canvas *canvas);
static void AlarmPage_Dismiss(void);

const Page alarmPage = {
    .draw = AlarmPage_Draw,
    .primaryAction = AlarmPage_Toggle,
    .secondaryAction = AlarmSettingsPage_Open,
};

static const Page ringingPage = {
    .draw = AlarmPage_DrawRinging,
    .primaryAction = AlarmPage_Dismiss,
    .secondaryAction = AlarmPage_Dismiss,
};

void AlarmPage_OpenRinging(void)
{
    Navigator_Open(&ringingPage);
}

// Not always on top: the finished timer can open over it
void AlarmPage_CloseRinging(void)
{
    Navigator_Remove(&ringingPage);
}

static void AlarmPage_Draw(Canvas *canvas)
{
    ASSERT(canvas != NULL);

    const AlarmSettings *alarm = &SettingsService_Get()->alarm;

    BigTimeView_Draw(canvas, "ALARM", alarm->hours, alarm->minutes);
    Canvas_DrawStringCentered(canvas, STATUS_Y, alarm->enabled ? "ON" : "OFF", 1U);
}

static void AlarmPage_Toggle(void)
{
    Settings settings = *SettingsService_Get();

    settings.alarm.enabled = !settings.alarm.enabled;

    (void)SettingsService_Save(&settings);
}

static void AlarmPage_DrawRinging(Canvas *canvas)
{
    ASSERT(canvas != NULL);

    const Ds3231DateTime *now = TimeService_Now();
    ASSERT(now != NULL);

    BigTimeView_Draw(canvas, "WAKE UP!", now->hours, now->minutes);
    Canvas_DrawStringCentered(canvas, STATUS_Y, "PRESS TO STOP", 1U);

    if (now->seconds % 2U != 0U) {
        Canvas_InvertRect(canvas, 0U, 0U, CANVAS_WIDTH, CANVAS_HEIGHT);
    }
}

static void AlarmPage_Dismiss(void)
{
    AlarmService_Dismiss();
    Navigator_Close();
}
