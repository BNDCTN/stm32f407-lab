/*
 * alarm_view.c - Clock
 */

#include <stddef.h>
#include <stdio.h>
#include "alarm_view.h"
#include "fault.h"
#include "font5x7.h"

#define TITLE_Y         4U
#define TIME_Y          20U
#define TIME_SCALE      3U
#define TIME_SAMPLE     "00:00"
#define DIGITS_SAMPLE   "00"
#define HIGHLIGHT_PAD   2U

void AlarmView_Draw(Canvas *canvas, const char *title, uint8_t hours, uint8_t minutes)
{
    ASSERT(canvas != NULL);
    ASSERT(title != NULL);

    char time[8];

    snprintf(time, sizeof(time), "%02u:%02u", hours, minutes);

    Canvas_DrawStringCentered(canvas, TITLE_Y, title, 1U);
    Canvas_DrawStringCentered(canvas, TIME_Y, time, TIME_SCALE);
}

void AlarmView_Highlight(Canvas *canvas, AlarmField field)
{
    ASSERT(canvas != NULL);
    ASSERT(field < ALARM_FIELD_COUNT);

    uint32_t timeWidth = Canvas_StringWidth(TIME_SAMPLE, TIME_SCALE);
    uint32_t digitsWidth = Canvas_StringWidth(DIGITS_SAMPLE, TIME_SCALE);
    uint32_t timeX = (CANVAS_WIDTH - timeWidth) / 2U;

    uint32_t x = field == ALARM_FIELD_HOURS ? timeX : timeX + timeWidth - digitsWidth;

    Canvas_InvertRect(canvas, (uint8_t)(x - HIGHLIGHT_PAD), TIME_Y - HIGHLIGHT_PAD,
                      (uint8_t)(digitsWidth + 2U * HIGHLIGHT_PAD),
                      (uint8_t)(FONT5X7_HEIGHT * TIME_SCALE + 2U * HIGHLIGHT_PAD));
}
