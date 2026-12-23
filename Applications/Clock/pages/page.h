/*
 * page.h - Clock
 *
 * One page of the user interface. The encoder switches pages (navigator.h).
 */

#ifndef PAGE_H_
#define PAGE_H_

#include "canvas.h"

// Pages leave the top right corner empty for the status icons (main.c)
#define PAGE_STATUS_X           119U
#define PAGE_STATUS_HEIGHT      11U
#define PAGE_TOP_LINE_WIDTH     (CANVAS_WIDTH - 2U * (CANVAS_WIDTH - PAGE_STATUS_X))

typedef struct {
    void (*draw)(Canvas *canvas);
    void (*turn)(int32_t steps);        // NULL: the encoder switches pages
    void (*primaryAction)(void);        // short press, NULL: the page has no action
    void (*secondaryAction)(void);
} Page;

#endif /* PAGE_H_ */
