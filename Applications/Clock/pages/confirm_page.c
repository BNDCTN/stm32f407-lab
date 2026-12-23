/*
 * confirm_page.c - Clock
 */

#include <stddef.h>
#include "confirm_page.h"
#include "fault.h"
#include "navigator.h"
#include "page.h"

#define MESSAGE_Y       4U
#define BUTTON_Y        36U
#define BUTTON_WIDTH    52U
#define BUTTON_HEIGHT   15U
#define BUTTON_PADDING  4U

typedef enum {
    BUTTON_SAVE,
    BUTTON_CANCEL,
    BUTTON_COUNT,
} ConfirmButton;

typedef struct {
    const char *label;
    uint8_t x;
} ButtonView;

static const ButtonView buttons[BUTTON_COUNT] = {
    [BUTTON_SAVE]   = { "SAVE",    8 },
    [BUTTON_CANCEL] = { "CANCEL", 68 },
};

static const char *message;
static ConfirmCallback callback;
static ConfirmButton selected;

static void ConfirmPage_Draw(Canvas *canvas);
static void ConfirmPage_DrawButton(Canvas *canvas, const ButtonView *button);
static void ConfirmPage_Turn(int32_t steps);
static void ConfirmPage_Accept(void);

static const Page confirmPage = {
    .draw = ConfirmPage_Draw,
    .turn = ConfirmPage_Turn,
    .primaryAction = ConfirmPage_Accept,
    .secondaryAction = Navigator_Close,
};

void ConfirmPage_Open(const char *question, ConfirmCallback onAnswer)
{
    ASSERT(question != NULL);
    ASSERT(Canvas_StringWidth(question, 1U) <= PAGE_TOP_LINE_WIDTH);
    ASSERT(onAnswer != NULL);

    message = question;
    callback = onAnswer;
    selected = BUTTON_SAVE;

    Navigator_Open(&confirmPage);
}

static void ConfirmPage_Draw(Canvas *canvas)
{
    ASSERT(canvas != NULL);

    Canvas_DrawStringCentered(canvas, MESSAGE_Y, message, 1U);

    for (uint32_t i = 0U; i < BUTTON_COUNT; i++) {
        ConfirmPage_DrawButton(canvas, &buttons[i]);
    }

    Canvas_InvertRect(canvas, buttons[selected].x, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT);
}

static void ConfirmPage_DrawButton(Canvas *canvas, const ButtonView *button)
{
    uint32_t padding = (BUTTON_WIDTH - Canvas_StringWidth(button->label, 1U)) / 2U;

    Canvas_DrawString(canvas, (uint8_t)(button->x + padding), BUTTON_Y + BUTTON_PADDING,
                      button->label);
}

static void ConfirmPage_Turn(int32_t steps)
{
    selected = steps > 0 ? BUTTON_CANCEL : BUTTON_SAVE;
}

static void ConfirmPage_Accept(void)
{
    // Closed first, so that the callback can close the page below
    Navigator_Close();
    callback(selected == BUTTON_SAVE);
}
