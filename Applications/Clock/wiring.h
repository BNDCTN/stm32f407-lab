/*
 * wiring.h - Clock
 *
 * What is connected to the board by hand in this project.
 * What is soldered on the board is in board.h.
 *
 *   SSD1306 display, DS3231 clock, BMP280 sensor    board
 *   SCL                                             PB8
 *   SDA                                             PB7
 *   SQW (DS3231 only)                               PE9
 *
 *   The DS3231 module also carries the AT24C32 EEPROM, on the same bus.
 *
 *   rotary encoder    board
 *   A (CLK)           PE7
 *   B (DT)            PE8
 *   button (SW)       PE10
 *   common pin, GND   GND
 *
 *   signal LED (through a resistor)    PA7
 *
 * The I2C read and write functions block until the transfer is done and return false
 * if the device did not answer. Do not call them from event handlers (ASSERT).
 */

#ifndef WIRING_H_
#define WIRING_H_

#include <stdbool.h>
#include <stdint.h>
#include "board.h"

// Call after Board_Init(). Occupies I2C1
void Wiring_DevicesInit(void);

bool Wiring_DisplayWrite(const uint8_t *data, uint32_t size);

// data: the register address, then the values
bool Wiring_ClockWrite(const uint8_t *data, uint32_t size);

// Reads size registers, starting with registerAddress
bool Wiring_ClockRead(uint8_t registerAddress, uint8_t *data, uint32_t size);

// Calls onTick once a second, right when the seconds change. Runs in interrupt
// context: keep it short. Needs the 1 Hz square wave: Ds3231_EnableSquareWave()
void Wiring_ClockEnableInterrupt(BoardEventHandler onTick);

// data: the register address, then the values
bool Wiring_SensorWrite(const uint8_t *data, uint32_t size);

// Reads size registers, starting with registerAddress
bool Wiring_SensorRead(uint8_t registerAddress, uint8_t *data, uint32_t size);

// data: the two-byte memory address, then the values
bool Wiring_StorageWrite(const uint8_t *data, uint32_t size);

// Sends txData (the memory address), then reads rxData
bool Wiring_StorageWriteRead(const uint8_t *txData, uint32_t txSize,
                             uint8_t *rxData, uint32_t rxSize);

// --- Rotary encoder ---

void Wiring_EncoderInit(void);

// On every edge of A or B, bounce included
void Wiring_EncoderEnableInterrupt(BoardEventHandler onChange);

bool Wiring_EncoderChannelAIsHigh(void);
bool Wiring_EncoderChannelBIsHigh(void);

// Raw level, not debounced
bool Wiring_EncoderButtonIsPressed(void);

// --- Signal ---

// Occupies TIM3 and DMA1 Stream2
void Wiring_SignalInit(void);

// pattern: duty 0..1000, one value per millisecond, static: DMA reads it.
// Played once, the output keeps the last value: end it with 0
void Wiring_SignalPlay(const uint16_t *pattern, uint16_t size, bool loop);

void Wiring_SignalStop(void);

// --- Stopwatch ---

// Occupies TIM5. Leaves the counter stopped at 0
void Wiring_StopwatchInit(void);

void Wiring_StopwatchStart(void);

void Wiring_StopwatchStop(void);

void Wiring_StopwatchReset(void);

// Since the last reset, wraps around after about 5 days
uint32_t Wiring_StopwatchReadMs(void);

#endif /* WIRING_H_ */
