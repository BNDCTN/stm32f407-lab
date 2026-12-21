/*
 * clock_page.c - Clock
 */

#include <stddef.h>
#include "clock_page.h"
#include "fault.h"
#include "services/time_service.h"
#include "clock_settings_page.h"
#include "views/clock_view.h"

static void ClockPage_Draw(Canvas *canvas);
static void ClockPage_OpenSettings(void);

const Page clockPage = {
    .draw = ClockPage_Draw,
    .primaryAction = NULL,
    .secondaryAction = ClockPage_OpenSettings
};

static void ClockPage_Draw(Canvas *canvas)
{
    ASSERT(canvas != NULL);

    const Ds3231DateTime *now = TimeService_Now();

    if (now == NULL) {
        Canvas_DrawStringCentered(canvas, 24, "--:--:--", 2U);
        return;
    }

    ClockView_Draw(canvas, now);
}

static void ClockPage_OpenSettings(void)
{
    ClockSettingsPage_Open();
}
