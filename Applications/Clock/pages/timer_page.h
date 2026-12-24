/*
 * timer_page.h - Clock
 *
 * The countdown timer. A short press starts, pauses and goes on; holding the button
 * sets the duration when the timer stands, otherwise resets it.
 */

#ifndef TIMER_PAGE_H_
#define TIMER_PAGE_H_

#include "page.h"

extern const Page timerPage;

// Opens over any page when the time is up. Any press resets the timer and goes back
void TimerPage_OpenFinished(void);

#endif /* TIMER_PAGE_H_ */
