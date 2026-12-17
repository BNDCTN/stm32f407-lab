/*
 * controls.c - Clock
 */

#include <stddef.h>
#include "controls.h"
#include "encoder.h"
#include "fault.h"
#include "wiring.h"

#define DEBOUNCE_MS     20U
#define LONG_PRESS_MS   800U

static Encoder encoder;
static PressDetector button;
static BoardEventHandler turnHandler;

// Only the interrupt writes it, the main loop only reads it
static volatile uint32_t position = 0U;
static uint32_t takenPosition = 0U;

static void Controls_HandleEncoderChange(void);

void Controls_Init(BoardEventHandler onTurn)
{
    ASSERT(onTurn != NULL);

    turnHandler = onTurn;

    Wiring_EncoderInit();
    Encoder_Init(&encoder, Wiring_EncoderChannelAIsHigh(), Wiring_EncoderChannelBIsHigh());
    PressDetector_Init(&button, DEBOUNCE_MS, LONG_PRESS_MS);
    Wiring_EncoderEnableInterrupt(Controls_HandleEncoderChange);
}

int32_t Controls_TakeSteps(void)
{
    uint32_t current = position;
    int32_t steps = (int32_t)(current - takenPosition);

    takenPosition = current;

    return steps;
}

PressAction Controls_UpdateButton(uint32_t nowMs)
{
    return PressDetector_Update(&button, nowMs, Wiring_EncoderButtonIsPressed());
}

static void Controls_HandleEncoderChange(void)
{
    int8_t step = Encoder_Update(&encoder, Wiring_EncoderChannelAIsHigh(),
                                 Wiring_EncoderChannelBIsHigh());

    if (step != 0) {
        position += (uint32_t)(int32_t)step;
        turnHandler();
    }
}
