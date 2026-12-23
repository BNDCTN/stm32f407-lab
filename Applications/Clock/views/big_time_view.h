/*
 * big_time_view.h - Clock
 *
 * A title and two numbers as "00:00" in big digits: the hours and minutes of the alarm,
 * the minutes and seconds of the timer.
 */

#ifndef BIG_TIME_VIEW_H_
#define BIG_TIME_VIEW_H_

#include <stdint.h>
#include "canvas.h"

typedef enum {
    BIG_TIME_FIELD_LEFT,
    BIG_TIME_FIELD_RIGHT,
    BIG_TIME_FIELD_COUNT,
} BigTimeField;

void BigTimeView_Draw(Canvas *canvas, const char *title, uint8_t left, uint8_t right);

// Call after BigTimeView_Draw: inverts the pixels already drawn
void BigTimeView_Highlight(Canvas *canvas, BigTimeField field);

#endif /* BIG_TIME_VIEW_H_ */
