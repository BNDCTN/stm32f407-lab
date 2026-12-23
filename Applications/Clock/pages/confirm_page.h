/*
 * confirm_page.h - Clock
 *
 * Asks a question with the answers SAVE and CANCEL. Opens over another page.
 */

#ifndef CONFIRM_PAGE_H_
#define CONFIRM_PAGE_H_

#include <stdbool.h>

typedef void (*ConfirmCallback)(bool confirmed);

// question: one line, up to 18 characters, must stay valid while the page is open.
// onAnswer runs after the page has closed. A long press goes back without calling it
void ConfirmPage_Open(const char *question, ConfirmCallback onAnswer);

#endif /* CONFIRM_PAGE_H_ */
