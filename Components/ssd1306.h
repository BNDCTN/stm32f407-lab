/*
 * ssd1306.h
 *
 * Monochrome 128x64 OLED display with the SSD1306 controller.
 *
 * Component: knows nothing about I2C, pins or the board. The caller gives a
 * function that delivers bytes to the display.
 *
 * Hides: the command set, the control byte and the layout of display memory
 * (one byte is 8 pixels of a column).
 *
 * Drawing changes only the framebuffer in RAM. Nothing appears on the screen
 * until Ssd1306_Update(), so a picture is never shown half-drawn.
 */

#ifndef SSD1306_H_
#define SSD1306_H_

#include <stdbool.h>
#include <stdint.h>

#define SSD1306_WIDTH   128U
#define SSD1306_HEIGHT  64U

// Control byte + one bit per pixel
#define SSD1306_FRAMEBUFFER_SIZE    (1U + SSD1306_WIDTH * SSD1306_HEIGHT / 8U)

// Sends size bytes to the display as one transfer.
// Returns false if the display did not answer
typedef bool (*Ssd1306Write)(const uint8_t *data, uint32_t size);

// Fields are private: use only the functions below.
// The struct is in the header only so the caller can allocate it statically
typedef struct {
    Ssd1306Write write;
    uint8_t framebuffer[SSD1306_FRAMEBUFFER_SIZE];
} Ssd1306;

// Configures the display and switches it on with an empty screen.
// Returns false if the display did not answer
bool Ssd1306_Init(Ssd1306 *oled, Ssd1306Write write);

// Shows the framebuffer. Returns false if the display did not answer
bool Ssd1306_Update(Ssd1306 *oled);

// --- Drawing (framebuffer only) ---

void Ssd1306_Clear(Ssd1306 *oled);
void Ssd1306_SetPixel(Ssd1306 *oled, uint8_t x, uint8_t y, bool enabled);

// x, y: top left corner. A symbol is 5x7 pixels (format: font5x7.h), its
// background is drawn too. It must fit on the screen (ASSERT)
void Ssd1306_DrawSymbol(Ssd1306 *oled, uint8_t x, uint8_t y, const uint8_t symbol[5]);
void Ssd1306_DrawChar(Ssd1306 *oled, uint8_t x, uint8_t y, char character);

// One line of ASCII text. Characters that do not fit on the right are skipped
void Ssd1306_DrawString(Ssd1306 *oled, uint8_t x, uint8_t y, const char *text);

// The same, but every pixel becomes a scale x scale square (scale >= 1):
// with scale 3 a symbol is 15x21 pixels
void Ssd1306_DrawSymbolScaled(Ssd1306 *oled, uint8_t x, uint8_t y,
                              const uint8_t symbol[5], uint8_t scale);
void Ssd1306_DrawCharScaled(Ssd1306 *oled, uint8_t x, uint8_t y,
                            char character, uint8_t scale);
void Ssd1306_DrawStringScaled(Ssd1306 *oled, uint8_t x, uint8_t y,
                              const char *text, uint8_t scale);

#endif /* SSD1306_H_ */
