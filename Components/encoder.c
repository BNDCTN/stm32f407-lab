/*
 * encoder.c
 */

#include <stddef.h>
#include "encoder.h"
#include "fault.h"

#define ENCODER_REST_STATE    3U    // A = 1, B = 1: both contacts open, pulled up
#define DETENT_MIN_PROGRESS   2     // of 4 transitions: tolerates one missed edge

// Index: (previous state << 2) | new state.
// +1 / -1 for a move to a neighbouring state, 0 for no change or for an
// impossible jump (both channels changed: an edge was missed)
static const int8_t transitionStep[16] = {
     0, -1, +1,  0,
    +1,  0,  0, -1,
    -1,  0,  0, +1,
     0, +1, -1,  0,
};

static uint8_t Encoder_State(bool a, bool b)
{
    return (uint8_t)(((a ? 1U : 0U) << 1) | (b ? 1U : 0U));
}

void Encoder_Init(Encoder *encoder, bool a, bool b)
{
    ASSERT(encoder != NULL);

    encoder->state = Encoder_State(a, b);
    encoder->progress = 0;
}

int8_t Encoder_Update(Encoder *encoder, bool a, bool b)
{
    ASSERT(encoder != NULL);

    uint8_t newState = Encoder_State(a, b);
    encoder->progress += transitionStep[(encoder->state << 2) | newState];
    encoder->state = newState;

    if (newState != ENCODER_REST_STATE) {
        return 0;
    }

    // Back at rest: a full move one way is a step, bounce or a half
    // turn and back has summed up to about zero
    int8_t step = 0;

    if (encoder->progress >= DETENT_MIN_PROGRESS) {
        step = 1;
    } else if (encoder->progress <= -DETENT_MIN_PROGRESS) {
        step = -1;
    }

    encoder->progress = 0;
    return step;
}
