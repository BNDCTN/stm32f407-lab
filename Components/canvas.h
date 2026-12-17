/*
 * canvas.h
 */

#ifndef CANVAS_H_
#define CANVAS_H_

#include <stdint.h>
#include <stdbool.h>

#define CANVAS_WIDTH    128
#define CANVAS_HEIGHT   64

typedef struct {
    uint8_t pixels[CANVAS_WIDTH * CANVAS_HEIGHT / 8];
} Canvas;

void Canvas_Clear(Canvas *canvas);
void Canvas_SetPixel(Canvas *canvas, uint8_t x, uint8_t y, bool enabled);

// x, y: top left corner. A symbol is 5x7 pixels (format: font5x7.h), its
// background is drawn too. It must fit on the screen (ASSERT)
void Canvas_DrawSymbol(Canvas *canvas, uint8_t x, uint8_t y, const uint8_t symbol[5]);

// One line of ASCII text. Characters that do not fit on the right are skipped
void Canvas_DrawString(Canvas *canvas, uint8_t x, uint8_t y, const char *text);
void Canvas_DrawSymbolScaled(Canvas *canvas, uint8_t x, uint8_t y,
                             const uint8_t symbol[5], uint8_t scale);
void Canvas_DrawStringScaled(Canvas *canvas, uint8_t x, uint8_t y,
                             const char *str, uint8_t scale);

uint32_t Canvas_StringWidth(const char *str, uint8_t scale);

#endif /* CANVAS_H_ */
