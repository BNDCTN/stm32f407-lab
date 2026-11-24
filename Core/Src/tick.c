/*
 * tick.c
 *
 *  Created on: 24 лист. 2026 р.
 *      Author: srhii
 */

#include "tick.h"

static volatile uint32_t ticks = 0;

void Tick_Increment(void)
{
    ticks++;
}

uint32_t Tick_GetMs(void)
{
    return ticks;
}
