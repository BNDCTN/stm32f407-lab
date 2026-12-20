/*
 * page.h - Clock
 *
 * One page of the user interface. The encoder switches pages (navigator.h).
 */

#ifndef PAGE_H_
#define PAGE_H_

#include "canvas.h"

typedef struct {
    void (*draw)(Canvas *canvas);
    void (*turn)(int32_t steps);        // NULL: the encoder switches pages
    void (*primaryAction)(void);        // short press, NULL: the page has no action
    void (*secondaryAction)(void);
} Page;

#endif /* PAGE_H_ */
