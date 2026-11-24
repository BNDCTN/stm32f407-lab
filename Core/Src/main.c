#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include "board.h"
#include "button.h"
#include "tick.h"
#include "led.h"

int main(void) {
	Button_Init();
	Board_Init();
	Led_Init();

	uint32_t lastButtonTick = Tick_GetMs();
	uint32_t lastLedTick = Tick_GetMs();

	while (1)
	{
	    uint32_t now = Tick_GetMs();

	    // Button debounce: every 1 ms
	    if ((uint32_t)(now - lastButtonTick) >= 1U) {
	        lastButtonTick++;
	        Button_Update();
	    }

	    // Handle confirmed button press
	    if (Button_WasPressed()) {
	        Led_Toggle();
	    }

	    // LED animation: every 10 ms
	    if ((uint32_t)(now - lastLedTick) >= 10U) {
	        lastLedTick += 10U;
	        Led_UpdateAll();
	    }
	}

	return 0;
}
