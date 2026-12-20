/*
 * canvas.c
 */

#include <string.h>
#include "canvas.h"
#include "fault.h"
#include "font5x7.h"

#define PIXELS_PER_BYTE 8U
#define CHAR_SPACING    1U

static void Canvas_DrawCharScaled(Canvas *canvas, uint8_t x, uint8_t y,
                                  char character, uint8_t scale);

void Canvas_Clear(Canvas *canvas)
{
    ASSERT(canvas != NULL);
    memset(canvas->pixels, 0x00, sizeof(canvas->pixels));
}

void Canvas_SetPixel(Canvas *canvas, uint8_t x, uint8_t y, bool enabled)
{
    ASSERT(canvas != NULL);
    ASSERT(x < CANVAS_WIDTH);
    ASSERT(y < CANVAS_HEIGHT);

    uint32_t index = (y / PIXELS_PER_BYTE) * CANVAS_WIDTH + x;
    uint8_t mask = (uint8_t)(1U << (y % PIXELS_PER_BYTE));

    if (enabled) {
        canvas->pixels[index] |= mask;
    } else {
        canvas->pixels[index] &= (uint8_t)~mask;
    }
}

void Canvas_DrawHLine(Canvas *canvas, uint8_t x, uint8_t y, uint8_t width)
{
    ASSERT(x + width <= CANVAS_WIDTH);

    for (uint32_t i = 0U; i < width; i++) {
        Canvas_SetPixel(canvas, (uint8_t)(x + i), y, true);
    }
}

void Canvas_DrawSymbolScaled(Canvas *canvas, uint8_t x, uint8_t y,
                             const uint8_t symbol[5], uint8_t scale)
{
    uint32_t width = FONT5X7_WIDTH * scale;
    uint32_t height = FONT5X7_HEIGHT * scale;

    ASSERT(symbol != NULL);
    ASSERT(scale > 0U);
    ASSERT(x + width <= CANVAS_WIDTH);
    ASSERT(y + height <= CANVAS_HEIGHT);

    for (uint32_t column = 0U; column < width; column++) {
        for (uint32_t row = 0U; row < height; row++) {
            bool enabled = (symbol[column / scale] & (1U << (row / scale))) != 0U;

            Canvas_SetPixel(canvas, (uint8_t)(x + column), (uint8_t)(y + row), enabled);
        }
    }
}

void Canvas_DrawStringScaled(Canvas *canvas, uint8_t x, uint8_t y,
                             const char *str, uint8_t scale)
{
    ASSERT(str != NULL);
    uint32_t charX = x;

    while (*str != '\0' && charX + FONT5X7_WIDTH * scale <= CANVAS_WIDTH) {
        Canvas_DrawCharScaled(canvas, (uint8_t)charX, y, *str, scale);

        charX += (FONT5X7_WIDTH + CHAR_SPACING) * scale;
        str++;
    }
}

void Canvas_DrawSymbol(Canvas *canvas, uint8_t x, uint8_t y, const uint8_t symbol[5])
{
    Canvas_DrawSymbolScaled(canvas, x, y, symbol, 1U);
}

void Canvas_DrawString(Canvas *canvas, uint8_t x, uint8_t y, const char *str)
{
    Canvas_DrawStringScaled(canvas, x, y, str, 1U);
}

void Canvas_DrawStringCentered(Canvas *canvas, uint8_t y, const char *str, uint8_t scale)
{
    uint32_t width = Canvas_StringWidth(str, scale);

    ASSERT(width <= CANVAS_WIDTH);
    uint8_t x = (uint8_t)((CANVAS_WIDTH - width) / 2U);

    Canvas_DrawStringScaled(canvas, x, y, str, scale);
}

void Canvas_InvertRect(Canvas *canvas, uint8_t x, uint8_t y, uint8_t width, uint8_t height)
{
    ASSERT(canvas != NULL);
    ASSERT(x + width <= CANVAS_WIDTH);
    ASSERT(y + height <= CANVAS_HEIGHT);

    uint32_t bottom = (uint32_t)y + height;

    for (uint32_t page = y / PIXELS_PER_BYTE; page * PIXELS_PER_BYTE < bottom; page++) {
        uint32_t top = page * PIXELS_PER_BYTE;
        uint8_t mask = 0xFF;

        if (y > top) {
            mask &= (uint8_t)(0xFF << (y - top));
        }
        if (bottom < top + PIXELS_PER_BYTE) {
            mask &= (uint8_t)(0xFF >> (top + PIXELS_PER_BYTE - bottom));
        }

        for (uint32_t column = x; column < (uint32_t)x + width; column++) {
            canvas->pixels[page * CANVAS_WIDTH + column] ^= mask;
        }
    }
}

uint32_t Canvas_StringWidth(const char *str, uint8_t scale)
{
    ASSERT(str != NULL);
    uint32_t strLen = strlen(str);

    if (strLen == 0U) { return 0; }
    return (uint32_t)(strLen * (scale * (FONT5X7_WIDTH + CHAR_SPACING))) - CHAR_SPACING * scale;
}

static void Canvas_DrawCharScaled(Canvas *canvas, uint8_t x, uint8_t y,
                                  char character, uint8_t scale)
{
    Canvas_DrawSymbolScaled(canvas, x, y, Font5x7_GetGlyph(character), scale);
}
