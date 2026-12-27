/*
 * st7789.c
 */

#include <stddef.h>
#include "fault.h"
#include "st7789.h"

#define CMD_SLPOUT  0x11U   // sleep out
#define CMD_INVON   0x21U
#define CMD_DISPON  0x29U
#define CMD_CASET   0x2AU   // column address set
#define CMD_RASET   0x2BU   // row address set
#define CMD_RAMWR   0x2CU   // memory write
#define CMD_MADCTL  0x36U   // memory access control: orientation, RGB/BGR
#define CMD_COLMOD  0x3AU   // pixel format

#define COLMOD_RGB565   0x55U
#define MADCTL_DEFAULT  0x00U   // portrait, top left origin, RGB order

#define PIXEL_BUFFER_SIZE   1024U   // in pixels
#define IMAGE_CHUNK_SIZE    ST7789_MAX_TRANSFER

static bool St7789_SetAddressWindow(const St7789 *lcd, uint16_t x, uint16_t y,
                                    uint16_t width, uint16_t height);

bool St7789_Init(St7789 *lcd, const St7789Port *port)
{
    ASSERT(lcd != NULL);
    ASSERT(port != NULL);

    lcd->port = port;

    port->setReset(true);
    port->delayMs(10U);

    port->setReset(false);
    port->delayMs(120U);

    if (!port->writeCommand(CMD_SLPOUT)) {
        return false;
    }

    port->delayMs(120U);

    return port->writeCommand(CMD_INVON)
        && port->writeCommand(CMD_COLMOD)
        && port->writeData((const uint8_t[]){COLMOD_RGB565}, 1U)
        && port->writeCommand(CMD_MADCTL)
        && port->writeData((const uint8_t[]){MADCTL_DEFAULT}, 1U)
        && port->writeCommand(CMD_DISPON);
}

bool St7789_FillRect(const St7789 *lcd, uint16_t x, uint16_t y,
                     uint16_t width, uint16_t height, uint16_t color)
{
    ASSERT(lcd != NULL);
    ASSERT(width > 0U && height > 0U);
    ASSERT((uint32_t)x + width <= ST7789_WIDTH);
    ASSERT((uint32_t)y + height <= ST7789_HEIGHT);

    const St7789Port *port = lcd->port;

    if (!St7789_SetAddressWindow(lcd, x, y, width, height)) {
        return false;
    }

    uint8_t buffer[PIXEL_BUFFER_SIZE * ST7789_BYTES_PER_PIXEL];

    uint32_t pixelCount = (uint32_t)width * height;
    uint32_t chunksNumber = pixelCount / PIXEL_BUFFER_SIZE;
    uint32_t remaining = pixelCount % PIXEL_BUFFER_SIZE;
    uint32_t usedPixels = pixelCount < PIXEL_BUFFER_SIZE ? pixelCount : PIXEL_BUFFER_SIZE;

    for (uint32_t j = 0; j < usedPixels; j++) {
        buffer[j * ST7789_BYTES_PER_PIXEL] = (uint8_t)(color >> 8U);
        buffer[j * ST7789_BYTES_PER_PIXEL + 1U] = (uint8_t)color;
    }

    for (uint32_t i = 0; i < chunksNumber; i++) {
        if (!port->writeData(buffer, sizeof(buffer))) {
            return false;
        }
    }

    if (remaining > 0U) {
        if (!port->writeData(buffer, remaining * ST7789_BYTES_PER_PIXEL)) {
            return false;
        }
    }

    return true;
}

bool St7789_DrawImage(const St7789 *lcd, uint16_t x, uint16_t y,
                      uint16_t width, uint16_t height,
                      const uint8_t *pixels, uint32_t size)
{
    ASSERT(lcd != NULL);
    ASSERT(width > 0U && height > 0U);
    ASSERT((uint32_t)x + width <= ST7789_WIDTH);
    ASSERT((uint32_t)y + height <= ST7789_HEIGHT);
    ASSERT(pixels != NULL);
    ASSERT(size == (uint32_t)width * height * ST7789_BYTES_PER_PIXEL);

    const St7789Port *port = lcd->port;

    if (!St7789_SetAddressWindow(lcd, x, y, width, height)) {
        return false;
    }

    uint32_t offset = 0;
    uint32_t chunksNumber = size / IMAGE_CHUNK_SIZE;
    uint32_t remaining = size % IMAGE_CHUNK_SIZE;

    for (uint32_t i = 0; i < chunksNumber; i++) {
        if (!port->writeData(pixels + offset, IMAGE_CHUNK_SIZE)) {
            return false;
        }

        offset += IMAGE_CHUNK_SIZE;
    }

    if (remaining > 0U) {
        if (!port->writeData(pixels + offset, remaining)) {
            return false;
        }
    }

    return true;
}

static bool St7789_SetAddressWindow(const St7789 *lcd, uint16_t x, uint16_t y,
                                    uint16_t width, uint16_t height)
{
    const St7789Port *port = lcd->port;

    uint16_t xEnd = (uint16_t)(x + width - 1U);
    uint16_t yEnd = (uint16_t)(y + height - 1U);

    uint8_t columns[] = {
        (uint8_t)(x >> 8U),
        (uint8_t)x,
        (uint8_t)(xEnd >> 8U),
        (uint8_t)xEnd
    };

    uint8_t rows[] = {
        (uint8_t)(y >> 8U),
        (uint8_t)y,
        (uint8_t)(yEnd >> 8U),
        (uint8_t)yEnd
    };

    return port->writeCommand(CMD_CASET)
        && port->writeData(columns, 4U)
        && port->writeCommand(CMD_RASET)
        && port->writeData(rows, 4U)
        && port->writeCommand(CMD_RAMWR);
}
