/*
 * navigator.h - Clock
 *
 * Keeps the current page and passes the encoder and the button to it. Other pages can
 * be opened over it.
 */

#ifndef NAVIGATOR_H_
#define NAVIGATOR_H_

#include <stdbool.h>
#include <stdint.h>
#include "canvas.h"
#include "pages/page.h"
#include "press_detector.h"

// pages must live as long as the navigator (static). Starts on the first page
void Navigator_Init(const Page *const *pages, uint32_t count);

// The page gets the steps if it has a turn function. Otherwise the pages are switched:
// after the last one comes the first one, in both directions
void Navigator_Turn(int32_t steps);

// Short press: the primary action of the page. Long press: the secondary one
void Navigator_Press(PressAction press);

// Opens a page over the current one, also over an opened one. page must be static
void Navigator_Open(const Page *page);

// Goes back to the page below. Only when a page is opened (ASSERT)
void Navigator_Close(void);

// Closes the top opened copy of page, also from under other opened pages.
// Only when that page is opened (ASSERT)
void Navigator_Remove(const Page *page);

void Navigator_Draw(Canvas *canvas);

// The page that gets the input and is drawn: the top opened one, or the current one
bool Navigator_IsActive(const Page *page);

#endif /* NAVIGATOR_H_ */
