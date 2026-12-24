/*
 * font5x7.h
 *
 * Fixed-width 5x7 font for the printable ASCII characters, 32 (space)..126 (~),
 * plus the degree sign in place of 127 and arrows and icons after it.
 * Knows nothing about displays: it only gives the picture of a character.
 *
 * Glyph format: 5 bytes, one per column, left to right.
 * In each byte bit 0 is the top pixel and bit 6 is the bottom one.
 *
 *   'A'    0x7E 0x09 0x09 0x09 0x7E
 *   bit 0    .    #    #    #    .
 *   bit 1    #    .    .    .    #
 *   bit 2    #    .    .    .    #
 *   bit 3    #    #    #    #    #
 *   bit 4    #    .    .    .    #
 *   bit 5    #    .    .    .    #
 *   bit 6    #    .    .    .    #
 */

#ifndef FONT5X7_H_
#define FONT5X7_H_

#include <stdint.h>

#define FONT5X7_WIDTH   5U
#define FONT5X7_HEIGHT  7U

// Separate literals: "\x7F" "C", because "\x7FC" would be one hex escape
#define FONT5X7_DEGREE       "\x7F"
#define FONT5X7_ARROW_UP     "\x80"
#define FONT5X7_ARROW_DOWN   "\x81"
#define FONT5X7_ARROW_RIGHT  "\x82"
#define FONT5X7_BELL         "\x83"
#define FONT5X7_HOURGLASS    "\x84"
#define FONT5X7_STOPWATCH    "\x85"

// Returns FONT5X7_WIDTH bytes. A character the font does not have gives '?'
const uint8_t *Font5x7_GetGlyph(char character);

#endif /* FONT5X7_H_ */
