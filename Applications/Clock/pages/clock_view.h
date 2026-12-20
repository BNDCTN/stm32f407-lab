/*
 * clock_view.h - Clock
 *
 * Draws the date, time and weekday. Shared by the clock page and its settings.
 */

#ifndef CLOCK_VIEW_H_
#define CLOCK_VIEW_H_

#include "canvas.h"
#include "ds3231.h"

typedef enum {
    CLOCK_FIELD_HOURS,
    CLOCK_FIELD_MINUTES,
    CLOCK_FIELD_DAY,
    CLOCK_FIELD_MONTH,
    CLOCK_FIELD_YEAR,
    CLOCK_FIELD_COUNT,
} ClockField;

void ClockView_Draw(Canvas *canvas, const Ds3231DateTime *dateTime);

// Call after ClockView_Draw: inverts the pixels already drawn
void ClockView_Highlight(Canvas *canvas, ClockField field);

#endif /* CLOCK_VIEW_H_ */
