/*
 * page.h - Clock
 *
 * One page of the user interface. The encoder switches pages (navigator.h).
 */

#ifndef PAGE_H_
#define PAGE_H_

#include "canvas.h"

// Pages leave both top corners empty for the status icons (main.c)
#define PAGE_STATUS_WIDTH       16U
#define PAGE_STATUS_HEIGHT      11U
#define PAGE_TOP_LINE_WIDTH     (CANVAS_WIDTH - 2U * PAGE_STATUS_WIDTH)

typedef struct {
    void (*draw)(Canvas *canvas);
    void (*turn)(int32_t steps);        // NULL: the encoder switches pages
    void (*primaryAction)(void);        // short press, NULL: the page has no action
    void (*secondaryAction)(void);
} Page;

#endif /* PAGE_H_ */
