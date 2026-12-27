/*
 * st7789.h
 *
 * Colour TFT display with the ST7789 controller, RGB565.
 *
 * Component: knows nothing about SPI, pins or the board. The caller gives the
 * functions that reach the display.
 *
 * Hides: the command set, the start sequence with its delays, the address
 * window and the byte order of pixels.
 *
 * The size is the whole memory of the controller. A smaller panel shows a part of it.
 */

#ifndef ST7789_H_
#define ST7789_H_

#include <stdbool.h>
#include <stdint.h>

#define ST7789_WIDTH    240U
#define ST7789_HEIGHT   320U

#define ST7789_BYTES_PER_PIXEL  2U
#define ST7789_MAX_TRANSFER     65534U  // DMA counts up to 65535 items; even, so pixels stay whole

typedef struct {
    // Both return false if the bytes could not be sent.
    // writeData gets at most ST7789_MAX_TRANSFER bytes per call
    bool (*writeCommand)(uint8_t command);
    bool (*writeData)(const uint8_t *data, uint32_t size);
    void (*setReset)(bool active);      // true holds the display in reset
    void (*delayMs)(uint32_t ms);
} St7789Port;

// Fields are private: use only the functions below.
// The struct is in the header only so the caller can allocate it statically
typedef struct {
    const St7789Port *port;
} St7789;

// Resets and configures the display and switches it on. The memory still holds random
// pixels: fill the screen before switching the backlight on.
// port must stay alive (static).
// Returns false if the bytes could not be sent. A missing display is not noticed
bool St7789_Init(St7789 *lcd, const St7789Port *port);

// Fills a rectangle with one colour. (0, 0) is the top left corner.
// The rectangle must not be empty and must fit the screen (ASSERT).
// Returns false like St7789_Init()
bool St7789_FillRect(const St7789 *lcd, uint16_t x, uint16_t y,
                     uint16_t width, uint16_t height, uint16_t color);

// Draws an image row by row from its top left corner, without copying it.
// pixels: RGB565, high byte first, so an array of uint16_t does not fit as is.
// size: bytes in pixels, exactly width * height * ST7789_BYTES_PER_PIXEL (ASSERT).
// The position and the size follow the rules of St7789_FillRect()
bool St7789_DrawImage(const St7789 *lcd, uint16_t x, uint16_t y,
                      uint16_t width, uint16_t height,
                      const uint8_t *pixels, uint32_t size);

#endif /* ST7789_H_ */
