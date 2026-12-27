/*
 * wiring.h - MediaViewer
 *
 * What is connected to the board by hand in this project.
 * What is soldered on the board is in board.h.
 *
 *   ST7789 display         board
 *   VCC                    3V
 *   GND                    GND
 *   SCL                    PB13 (SPI2_SCK)
 *   SDA                    PB15 (SPI2_MOSI)
 *   CS                     PB12
 *   DC                     PB14
 *   RES                    PB11
 *   BLK                    PB1
 *
 * The same wiring as in Tools/lcd_diag.
 */

#ifndef WIRING_H_
#define WIRING_H_

#include <stdbool.h>
#include <stdint.h>

// Call after Board_Init(). Occupies SPI2.
// The display stays in reset with the backlight off
void Wiring_DisplayInit(void);

// Both send one transfer: CS is low from the first bit to the last.
// Return false if the SPI is stuck
bool Wiring_DisplayWriteCommand(uint8_t command);
bool Wiring_DisplayWriteData(const uint8_t *data, uint32_t size);

// true holds the display in reset
void Wiring_DisplaySetReset(bool active);

void Wiring_DisplaySetBacklight(bool on);

#endif /* WIRING_H_ */
