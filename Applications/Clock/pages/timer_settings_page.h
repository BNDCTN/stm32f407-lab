/*
 * timer_settings_page.h - Clock
 *
 * Sets the timer duration. Not in the list of pages: the timer page opens it.
 */

#ifndef TIMER_SETTINGS_PAGE_H_
#define TIMER_SETTINGS_PAGE_H_

// Starts from the current duration. A press after the seconds sets it,
// holding the button goes back without changes
void TimerSettingsPage_Open(void);

#endif /* TIMER_SETTINGS_PAGE_H_ */
