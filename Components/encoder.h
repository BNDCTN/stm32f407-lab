/*
 * encoder.h
 *
 * Mechanical rotary encoder (quadrature, channels A and B).
 *
 * Component: knows nothing about pins, boards, interrupts or what a turn
 * means. The caller reports the levels of A and B after every change of
 * either of them and gets back the finished steps (detents).
 *
 * Hides: direction decoding and contact bounce.
 *   One detent walks A/B through 4 states (Gray code), and only one channel
 *   changes at a time. Each valid change is counted as +1 or -1. Bounce makes
 *   a channel flip back and forth between two neighbouring states, so its
 *   +1/-1 cancel out. A step is reported only when the encoder is back in
 *   the rest state (A and B high) after moving most of the cycle one way.
 *   No timing is needed.
 *
 * Which direction is +1 depends on the wiring: swap A and B if it is reversed.
 */

#ifndef ENCODER_H_
#define ENCODER_H_

#include <stdbool.h>
#include <stdint.h>

// Fields are private: use only the functions below
typedef struct {
    uint8_t state;      // (A << 1) | B
    int8_t  progress;   // transitions counted since the last rest state
} Encoder;

// a, b: current levels, so the first change is decoded correctly
void Encoder_Init(Encoder *encoder, bool a, bool b);

// Call after every change of A or B (both edges of both channels).
// Returns +1 or -1 when a detent is completed, otherwise 0.
int8_t Encoder_Update(Encoder *encoder, bool a, bool b);

#endif /* ENCODER_H_ */
