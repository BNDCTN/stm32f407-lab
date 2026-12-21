/*
 * clock_settings_page.c - Clock
 */

#include <stddef.h>
#include "clock_settings_page.h"
#include "fault.h"
#include "navigator.h"
#include "page.h"
#include "services/time_service.h"
#include "views/clock_view.h"
#include "calendar.h"
#include "confirm_page.h"

static Ds3231DateTime draft;
static ClockField field;

static void ClockSettingsPage_Draw(Canvas *canvas);
static void ClockSettingsPage_Turn(int32_t steps);
static void ClockSettingsPage_Next(void);
static void ClockSettingsPage_Finish(bool confirmed);
static int32_t ClockSettingsPage_Wrap(int32_t value, int32_t min, int32_t max);

static const Page clockSettingsPage = {
    .draw = ClockSettingsPage_Draw,
    .turn = ClockSettingsPage_Turn,
    .primaryAction = ClockSettingsPage_Next,
    .secondaryAction = Navigator_Close,
};

void ClockSettingsPage_Open(void)
{
    const Ds3231DateTime *now = TimeService_Now();

    // The clock has not answered yet: there is nothing to set
    if (now == NULL) {
        return;
    }

    draft = *now;
    draft.seconds = 0U;
    field = CLOCK_FIELD_HOURS;

    Navigator_Open(&clockSettingsPage);
}

static void ClockSettingsPage_Draw(Canvas *canvas)
{
    ASSERT(canvas != NULL);

    ClockView_Draw(canvas, &draft);
    ClockView_Highlight(canvas, field);
}

static void ClockSettingsPage_Turn(int32_t steps)
{
    uint8_t lastDay = Calendar_DaysInMonth(draft.year, draft.month);

    switch (field) {
    case CLOCK_FIELD_HOURS:
        draft.hours = (uint8_t)ClockSettingsPage_Wrap(draft.hours + steps, 0U, 23U);
        break;

    case CLOCK_FIELD_MINUTES:
        draft.minutes = (uint8_t)ClockSettingsPage_Wrap(draft.minutes + steps, 0U, 59U);
        break;

    case CLOCK_FIELD_DAY:
        draft.day = (uint8_t)ClockSettingsPage_Wrap(draft.day + steps, 1, lastDay);
        break;

    case CLOCK_FIELD_MONTH:
        draft.month = (uint8_t)ClockSettingsPage_Wrap(draft.month + steps, 1, 12);
        break;

    case CLOCK_FIELD_YEAR:
        draft.year = (uint16_t)ClockSettingsPage_Wrap(draft.year + steps, 2000, 2099);
        break;

    default:
        break;
    }

    // The month or the year may have changed
    lastDay = Calendar_DaysInMonth(draft.year, draft.month);

    if (draft.day > lastDay) {
        draft.day = lastDay;
    }

    draft.weekday = Calendar_Weekday(draft.year, draft.month, draft.day);
}

static void ClockSettingsPage_Next(void)
{
    if (field < CLOCK_FIELD_COUNT - 1) {
        field++;
        return;
    }

    ConfirmPage_Open("SAVE CHANGES?", ClockSettingsPage_Finish);
}

static void ClockSettingsPage_Finish(bool confirmed)
{
    // Stays open if the clock did not answer: the user can try again
    if (confirmed && !TimeService_Set(draft)) {
        return;
    }

    Navigator_Close();
}

static int32_t ClockSettingsPage_Wrap(int32_t value, int32_t min, int32_t max)
{
    int32_t count = max - min + 1;
    int32_t offset = (value - min) % count;

    if (offset < 0) {
        offset += count;
    }

    return min + offset;
}
