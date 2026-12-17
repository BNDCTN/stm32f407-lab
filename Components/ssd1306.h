/*
 * ssd1306.h
 *
 * Monochrome 128x64 OLED display with the SSD1306 controller.
 *
 * Component: knows nothing about I2C, pins or the board. The caller gives a
 * function that delivers bytes to the display.
 *
 * Hides: the command set, the control byte and how a frame is split into
 * transfers. Drawing is not here: the caller prepares a whole frame.
 */

#ifndef SSD1306_H_
#define SSD1306_H_

#include <stdbool.h>
#include <stdint.h>

#define SSD1306_WIDTH       128U
#define SSD1306_HEIGHT      64U
#define SSD1306_FRAME_SIZE  (SSD1306_WIDTH * SSD1306_HEIGHT / 8U)

// Sends size bytes to the display as one transfer.
// Returns false if the display did not answer
typedef bool (*Ssd1306Write)(const uint8_t *data, uint32_t size);

// Fields are private: use only the functions below.
// The struct is in the header only so the caller can allocate it statically
typedef struct {
    Ssd1306Write write;
} Ssd1306;

// Configures the display and switches it on with an empty screen.
// Returns false if the display did not answer
bool Ssd1306_Init(Ssd1306 *oled, Ssd1306Write write);

// Shows a whole frame of SSD1306_FRAME_SIZE bytes. Pixel (x, y) is bit y % 8
// of byte (y / 8) * SSD1306_WIDTH + x.
// Returns false if the display did not answer
bool Ssd1306_Update(const Ssd1306 *oled, const uint8_t *pixels, uint32_t size);

#endif /* SSD1306_H_ */
