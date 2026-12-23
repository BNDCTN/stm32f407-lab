/*
 * alarm_page.h - Clock
 *
 * The alarm time and whether it is on. A short press turns it on or off.
 */

#ifndef ALARM_PAGE_H_
#define ALARM_PAGE_H_

#include "page.h"

extern const Page alarmPage;

// Opens over any page. Any press stops the alarm and goes back
void AlarmPage_OpenRinging(void);

// When the alarm has stopped by itself
void AlarmPage_CloseRinging(void);

#endif /* ALARM_PAGE_H_ */
