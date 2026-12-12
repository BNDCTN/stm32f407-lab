/*
 * wiring.h - Clock
 *
 * What is connected to the board by hand in this project.
 * What is soldered on the board is in board.h.
 *
 *   display module    board
 *   SCL               PB8
 *   SDA               PB7
 */

#ifndef WIRING_H_
#define WIRING_H_

#include <stdbool.h>
#include <stdint.h>

// Call after Board_Init(). Occupies I2C1
void Wiring_DisplayInit(void);

// Sends bytes to the display. Returns false if it did not answer.
// Blocks until everything is sent. Not for event handlers (ASSERT).
bool Wiring_DisplayWrite(const uint8_t *data, uint32_t size);

#endif /* WIRING_H_ */
