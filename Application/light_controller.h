/*
 * light_controller.h
 *
 * Device behaviour: what the LEDs do in response to the user.
 *
 * Controller: makes decisions and commands components and the board,
 * but does not know how they work inside.
 *
 * Current rules:
 *   - a button press toggles the breathing animation on and off;
 *   - every start of the animation begins from dark;
 *   - while the animation is off, all LEDs are dark.
 */

#ifndef LIGHT_CONTROLLER_H_
#define LIGHT_CONTROLLER_H_

void LightController_Init(void);

void LightController_OnButtonPress(void);

// Advances the animation by one step. Call it with a fixed period:
// the animation speed depends on it.
void LightController_Update(void);

#endif /* LIGHT_CONTROLLER_H_ */
