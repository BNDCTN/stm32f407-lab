/*
 * alarm_settings_page.c - Clock
 */

#include <stddef.h>
#include "alarm_settings_page.h"
#include "confirm_page.h"
#include "fault.h"
#include "navigator.h"
#include "page.h"
#include "services/settings_service.h"
#include "views/alarm_view.h"

static Settings draft;
static AlarmField field;

static void AlarmSettingsPage_Draw(Canvas *canvas);
static void AlarmSettingsPage_Turn(int32_t steps);
static void AlarmSettingsPage_Next(void);
static void AlarmSettingsPage_Finish(bool confirmed);
static uint8_t AlarmSettingsPage_Wrap(int32_t value, int32_t count);

static const Page alarmSettingsPage = {
    .draw = AlarmSettingsPage_Draw,
    .turn = AlarmSettingsPage_Turn,
    .primaryAction = AlarmSettingsPage_Next,
    .secondaryAction = Navigator_Close,
};

void AlarmSettingsPage_Open(void)
{
    draft = *SettingsService_Get();
    field = ALARM_FIELD_HOURS;

    Navigator_Open(&alarmSettingsPage);
}

static void AlarmSettingsPage_Draw(Canvas *canvas)
{
    ASSERT(canvas != NULL);

    AlarmView_Draw(canvas, "SET ALARM", draft.alarm.hours, draft.alarm.minutes);
    AlarmView_Highlight(canvas, field);
}

static void AlarmSettingsPage_Turn(int32_t steps)
{
    switch (field) {
    case ALARM_FIELD_HOURS:
        draft.alarm.hours = AlarmSettingsPage_Wrap(draft.alarm.hours + steps, 24);
        break;

    case ALARM_FIELD_MINUTES:
        draft.alarm.minutes = AlarmSettingsPage_Wrap(draft.alarm.minutes + steps, 60);
        break;

    default:
        break;
    }
}

static void AlarmSettingsPage_Next(void)
{
    if (field < ALARM_FIELD_COUNT - 1) {
        field++;
        return;
    }

    ConfirmPage_Open("SAVE CHANGES?", AlarmSettingsPage_Finish);
}

static void AlarmSettingsPage_Finish(bool confirmed)
{
    if (confirmed) {
        draft.alarm.enabled = true;

        // Stays open if the storage did not answer: the user can try again
        if (!SettingsService_Save(&draft)) {
            return;
        }
    }

    Navigator_Close();
}

static uint8_t AlarmSettingsPage_Wrap(int32_t value, int32_t count)
{
    int32_t wrapped = value % count;

    return (uint8_t)(wrapped < 0 ? wrapped + count : wrapped);
}
