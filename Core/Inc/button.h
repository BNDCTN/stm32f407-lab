/*
 * button.h
 *
 *  Created on: 24 лист. 2026 р.
 *      Author: srhii
 */

#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include <stdbool.h>

void Button_Init(void);
void Button_OnInterrupt(void);
void Button_Update(void);
bool Button_WasPressed(void);

#endif /* INC_BUTTON_H_ */
