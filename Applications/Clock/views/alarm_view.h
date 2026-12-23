/*
 * alarm_view.h - Clock
 *
 * A title and the time in big digits. Shared by the alarm pages.
 */

#ifndef ALARM_VIEW_H_
#define ALARM_VIEW_H_

#include <stdint.h>
#include "canvas.h"

typedef enum {
    ALARM_FIELD_HOURS,
    ALARM_FIELD_MINUTES,
    ALARM_FIELD_COUNT,
} AlarmField;

void AlarmView_Draw(Canvas *canvas, const char *title, uint8_t hours, uint8_t minutes);

// Call after AlarmView_Draw: inverts the pixels already drawn
void AlarmView_Highlight(Canvas *canvas, AlarmField field);

#endif /* ALARM_VIEW_H_ */
