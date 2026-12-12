/*
 * light_controller.h
 *
 * Device behaviour: what the LEDs do in response to the user.
 *
 * Controller: makes decisions and commands components and the board,
 * but does not know how they work inside.
 *
 * Current rules:
 *   - a button press toggles the breathing animation of the on-board LEDs;
 *   - every start of the animation begins from dark;
 *   - while the animation is off, the on-board LEDs are dark;
 *   - the LED wired to PA1 is a dimmer: steady brightness set by the encoder,
 *     the button does not touch it.
 */

#ifndef LIGHT_CONTROLLER_H_
#define LIGHT_CONTROLLER_H_

#include <stdint.h>

void LightController_Init(void);

void LightController_OnButtonPress(void);

// steps > 0 brighter, < 0 dimmer; the level stops at dark and full
void LightController_OnDimmerTurn(int32_t steps);

// Advances the animation by one step. Call it with a fixed period:
// the animation speed depends on it.
void LightController_Update(void);

#endif /* LIGHT_CONTROLLER_H_ */
