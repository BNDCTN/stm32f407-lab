/*
 * navigator.c - Clock
 */

#include <stddef.h>
#include <stdlib.h>
#include "navigator.h"
#include "fault.h"

typedef struct PageStack {
    const Page *page;
    struct PageStack *opener;
} PageStack;

static const Page *const *pageList;
static uint32_t pageCount;
static uint32_t current;
static PageStack *stack;

typedef void (*NavigatorAction)(void);

static void Navigator_Run(NavigatorAction action);
static const Page *Navigator_ActivePage(void);

void Navigator_Init(const Page *const *pages, uint32_t count)
{
    ASSERT(pages != NULL);
    ASSERT(count > 0);

    pageList = pages;
    pageCount = count;
    current = 0;
}

void Navigator_Turn(int32_t steps)
{
    ASSERT(pageList != NULL);

    const Page *page = Navigator_ActivePage();

    if (page->turn != NULL) {
        page->turn(steps);
        return;
    }

    // The pages under an opened one are not switched
    if (stack != NULL) {
        return;
    }

    int32_t count = (int32_t)pageCount;
    int32_t index = ((int32_t)current + steps) % count;

    if (index < 0) {
        index += count;
    }

    current = (uint32_t)index;
}

void Navigator_Press(PressAction press)
{
    ASSERT(pageList != NULL);
    ASSERT(current < pageCount);

    const Page *page = Navigator_ActivePage();

    switch (press) {
    case PRESS_SHORT:
        Navigator_Run(page->primaryAction);
        break;

    case PRESS_LONG:
        Navigator_Run(page->secondaryAction);
        break;

    case PRESS_NONE:
    default:
        break;
    }
}

void Navigator_Draw(Canvas *canvas)
{
    ASSERT(pageList != NULL);
    ASSERT(current < pageCount);

    const Page *page = Navigator_ActivePage();

    page->draw(canvas);
}

void Navigator_Open(const Page *page)
{
    ASSERT(page != NULL);

    PageStack *next = malloc(sizeof(PageStack));
    ASSERT(next != NULL);

    next->page = page;
    next->opener = stack;
    stack = next;
}

void Navigator_Close(void)
{
    ASSERT(stack != NULL);

    PageStack *closed = stack;

    stack = closed->opener;
    free(closed);
}

void Navigator_Remove(const Page *page)
{
    ASSERT(page != NULL);

    PageStack **link = &stack;

    while (*link != NULL && (*link)->page != page) {
        link = &(*link)->opener;
    }

    ASSERT(*link != NULL);

    PageStack *removed = *link;

    *link = removed->opener;
    free(removed);
}

bool Navigator_IsActive(const Page *page)
{
    ASSERT(pageList != NULL);

    return Navigator_ActivePage() == page;
}

static void Navigator_Run(NavigatorAction action)
{
    if (action != NULL) {
        action();
    }
}

static const Page *Navigator_ActivePage(void)
{
    return stack != NULL ? stack->page : pageList[current];
}
