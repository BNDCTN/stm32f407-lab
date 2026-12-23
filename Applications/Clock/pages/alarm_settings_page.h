/*
 * alarm_settings_page.h - Clock
 *
 * Sets the alarm time. Not in the list of pages: the alarm page opens it.
 */

#ifndef ALARM_SETTINGS_PAGE_H_
#define ALARM_SETTINGS_PAGE_H_

// Starts from the current alarm time. Nothing changes until SAVE is chosen,
// SAVE also turns the alarm on
void AlarmSettingsPage_Open(void);

#endif /* ALARM_SETTINGS_PAGE_H_ */
