/*
 * ds3231.h
 *
 * Real-time clock DS3231.
 *
 * Component: knows nothing about I2C, pins or the board. The caller gives two
 * functions: one reads the registers of the clock, the other writes them.
 *
 * Hides: the register map, BCD, the 12/24-hour mode and the control bits.
 */

#ifndef DS3231_H_
#define DS3231_H_

#include <stdbool.h>
#include <stdint.h>

// Reads size registers in one transfer, starting with registerAddress.
// Returns false if the clock did not answer
typedef bool (*Ds3231Read)(uint8_t registerAddress, uint8_t *data, uint32_t size);

// Sends size bytes in one transfer: the register address, then the values
typedef bool (*Ds3231Write)(const uint8_t *data, uint32_t size);

typedef struct {
    uint16_t year;      // 2000..2099
    uint8_t month;      // 1..12
    uint8_t day;        // 1..31
    uint8_t weekday;    // 1..7, which day is 1 is decided when the clock is set
    uint8_t hours;      // 0..23
    uint8_t minutes;    // 0..59
    uint8_t seconds;    // 0..59
} Ds3231DateTime;

// Fields are private: use only the functions below
typedef struct {
    Ds3231Read read;
    Ds3231Write write;
} Ds3231;

void Ds3231_Init(Ds3231 *clock, Ds3231Read read, Ds3231Write write);

// Returns false if the clock did not answer, dateTime is then left unchanged
bool Ds3231_ReadDateTime(const Ds3231 *clock, Ds3231DateTime *dateTime);

// Switches the clock to the 24-hour mode. The weekday is not checked against the date.
// Returns false if the clock did not answer
bool Ds3231_SetDateTime(const Ds3231 *clock, const Ds3231DateTime *dateTime);

// lost: the clock was stopped (no power and no battery), so its time is wrong until
// Ds3231_SetDateTime(). Returns false if the clock did not answer, lost is then unchanged
bool Ds3231_IsTimeLost(const Ds3231 *clock, bool *lost);

// 1 Hz on the INT/SQW pin. Returns false if the clock did not answer
bool Ds3231_EnableSquareWave(const Ds3231 *clock);

#endif /* DS3231_H_ */
