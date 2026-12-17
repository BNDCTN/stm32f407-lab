/*
 * ssd1306.c
 */

#include <stddef.h>
#include <string.h>
#include "ssd1306.h"
#include "fault.h"

// First byte of every transfer: what the rest of it is
#define CONTROL_COMMANDS    0x00U
#define CONTROL_DATA        0x40U

#define PIXELS_PER_BYTE     8U

static bool Ssd1306_Clear(const Ssd1306 *oled);
static bool Ssd1306_SendPage(const Ssd1306 *oled, const uint8_t *page);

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

    // Display RAM holds random data after power-on, so it is cleared
    // before the display is switched on
    return oled->write(configure, sizeof(configure))
           && Ssd1306_Clear(oled)
           && oled->write(switchOn, sizeof(switchOn));
}

bool Ssd1306_Update(const Ssd1306 *oled, const uint8_t *pixels, uint32_t size)
{
    ASSERT(oled != NULL);
    ASSERT(oled->write != NULL);    // Ssd1306_Init() was not called
    ASSERT(pixels != NULL);
    ASSERT(size == SSD1306_FRAME_SIZE);

    // The display continues from where the last transfer stopped. Starting from
    // the corner every time keeps one broken transfer from shifting the picture.
    static const uint8_t wholeScreen[] = {
        CONTROL_COMMANDS,
        0x21, 0x00, SSD1306_WIDTH - 1U,                         // Column Address
        0x22, 0x00, SSD1306_HEIGHT / PIXELS_PER_BYTE - 1U,      // Page Address
    };

    if (!oled->write(wholeScreen, sizeof(wholeScreen))) {
        return false;
    }

    for (uint8_t page = 0; page < SSD1306_HEIGHT / PIXELS_PER_BYTE; page++) {
        if (!Ssd1306_SendPage(oled, pixels + page * SSD1306_WIDTH)) {
            return false;
        }
    }

    return true;
}

// One page per transfer: a whole frame plus the control byte would not fit the small stack
static bool Ssd1306_SendPage(const Ssd1306 *oled, const uint8_t *page)
{
    uint8_t buffer[SSD1306_WIDTH + 1];

    buffer[0] = CONTROL_DATA;
    memcpy(buffer + 1, page, SSD1306_WIDTH);

    return oled->write(buffer, sizeof(buffer));
}

static bool Ssd1306_Clear(const Ssd1306 *oled)
{
    static const uint8_t blank[SSD1306_FRAME_SIZE] = { 0 };

    return Ssd1306_Update(oled, blank, sizeof(blank));
}
