/*
 * ssd1306.c
 */

#include <stddef.h>
#include <string.h>
#include "ssd1306.h"
#include "fault.h"
#include "font5x7.h"

// First byte of every transfer: what the rest of it is
#define CONTROL_COMMANDS    0x00U
#define CONTROL_DATA        0x40U

#define PIXELS_PER_BYTE     8U
#define CHAR_SPACING        1U      // empty columns between characters

bool Ssd1306_Init(Ssd1306 *oled, Ssd1306Write write)
{
    ASSERT(oled != NULL);
    ASSERT(write != NULL);

    static const uint8_t configure[] = {
        CONTROL_COMMANDS,
        0xAE,       // Display OFF
        0x8D, 0x14, // Charge Pump: on
        0xA8, 0x3F, // Multiplex Ratio: 64 rows
        0xA4,       // Show the content of display RAM
        0x20, 0x00, // Memory Addressing Mode: horizontal
        0xDA, 0x12, // COM Pins Hardware Configuration
        0xA1,       // Segment Remap       \ together rotate the picture
        0xC8,       // COM Scan Direction  / by 180 degrees
    };

    static const uint8_t switchOn[] = {
        CONTROL_COMMANDS,
        0xAF,       // Display ON
    };

    oled->write = write;
    Ssd1306_Clear(oled);

    // Display RAM holds random data after power-on, so it is cleared
    // before the display is switched on
    return oled->write(configure, sizeof(configure))
           && Ssd1306_Update(oled)
           && oled->write(switchOn, sizeof(switchOn));
}

bool Ssd1306_Update(Ssd1306 *oled)
{
    ASSERT(oled != NULL);
    ASSERT(oled->write != NULL);    // Ssd1306_Init() was not called

    // The display continues from where the last transfer stopped. Starting from
    // the corner every time keeps one broken transfer from shifting the picture.
    static const uint8_t wholeScreen[] = {
        CONTROL_COMMANDS,
        0x21, 0x00, SSD1306_WIDTH - 1U,                         // Column Address
        0x22, 0x00, SSD1306_HEIGHT / PIXELS_PER_BYTE - 1U,      // Page Address
    };

    return oled->write(wholeScreen, sizeof(wholeScreen))
           && oled->write(oled->framebuffer, sizeof(oled->framebuffer));
}

void Ssd1306_Clear(Ssd1306 *oled)
{
    ASSERT(oled != NULL);

    memset(oled->framebuffer, 0x00, sizeof(oled->framebuffer));
    oled->framebuffer[0] = CONTROL_DATA;
}

void Ssd1306_SetPixel(Ssd1306 *oled, uint8_t x, uint8_t y, bool enabled)
{
    ASSERT(oled != NULL);
    ASSERT(x < SSD1306_WIDTH);
    ASSERT(y < SSD1306_HEIGHT);

    // + 1: the control byte comes first
    uint32_t index = (y / PIXELS_PER_BYTE) * SSD1306_WIDTH + x + 1U;
    uint8_t mask = (uint8_t)(1U << (y % PIXELS_PER_BYTE));

    if (enabled) {
        oled->framebuffer[index] |= mask;
    } else {
        oled->framebuffer[index] &= (uint8_t)~mask;
    }
}

void Ssd1306_DrawSymbolScaled(Ssd1306 *oled, uint8_t x, uint8_t y,
                              const uint8_t symbol[5], uint8_t scale)
{
    uint32_t width = FONT5X7_WIDTH * scale;
    uint32_t height = FONT5X7_HEIGHT * scale;

    ASSERT(symbol != NULL);
    ASSERT(scale > 0U);
    ASSERT(x + width <= SSD1306_WIDTH);
    ASSERT(y + height <= SSD1306_HEIGHT);

    for (uint32_t column = 0U; column < width; column++) {
        for (uint32_t row = 0U; row < height; row++) {
            bool enabled = (symbol[column / scale] & (1U << (row / scale))) != 0U;

            Ssd1306_SetPixel(oled, (uint8_t)(x + column), (uint8_t)(y + row), enabled);
        }
    }
}

void Ssd1306_DrawCharScaled(Ssd1306 *oled, uint8_t x, uint8_t y,
                            char character, uint8_t scale)
{
    Ssd1306_DrawSymbolScaled(oled, x, y, Font5x7_GetGlyph(character), scale);
}

void Ssd1306_DrawStringScaled(Ssd1306 *oled, uint8_t x, uint8_t y,
                              const char *text, uint8_t scale)
{
    ASSERT(text != NULL);

    uint32_t charX = x;

    while (*text != '\0' && charX + FONT5X7_WIDTH * scale <= SSD1306_WIDTH) {
        Ssd1306_DrawCharScaled(oled, (uint8_t)charX, y, *text, scale);

        charX += (FONT5X7_WIDTH + CHAR_SPACING) * scale;
        text++;
    }
}

void Ssd1306_DrawSymbol(Ssd1306 *oled, uint8_t x, uint8_t y, const uint8_t symbol[5])
{
    Ssd1306_DrawSymbolScaled(oled, x, y, symbol, 1U);
}

void Ssd1306_DrawChar(Ssd1306 *oled, uint8_t x, uint8_t y, char character)
{
    Ssd1306_DrawCharScaled(oled, x, y, character, 1U);
}

void Ssd1306_DrawString(Ssd1306 *oled, uint8_t x, uint8_t y, const char *text)
{
    Ssd1306_DrawStringScaled(oled, x, y, text, 1U);
}
