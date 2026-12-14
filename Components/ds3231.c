/*
 * ds3231.c
 */

#include <stddef.h>
#include "ds3231.h"
#include "fault.h"

// Register addresses, they go one after another
enum {
    REGISTER_SECONDS,
    REGISTER_MINUTES,
    REGISTER_HOURS,
    REGISTER_WEEKDAY,
    REGISTER_DAY,
    REGISTER_MONTH,
    REGISTER_YEAR,
    DATE_TIME_REGISTER_COUNT
};

#define REGISTER_CONTROL    0x0EU
#define CONTROL_INTCN       0x04U       // 1 - alarm interrupts instead of the square wave
#define CONTROL_RATE_MASK   0x18U       // RS2, RS1: 00 - 1 Hz

#define REGISTER_STATUS     0x0FU
#define STATUS_OSF          0x80U       // the oscillator was stopped, stays 1 until cleared

#define HOURS_12_MODE       0x40U       // 0 - 24-hour mode
#define HOURS_PM            0x20U       // only in 12-hour mode
#define HOURS_12_MASK       0x1FU
#define HOURS_24_MASK       0x3FU
#define MONTH_MASK          0x1FU       // bit 7 is the century flag

#define FIRST_YEAR          2000U

static bool Ds3231_ClearTimeLost(const Ds3231 *clock);
static uint8_t Ds3231_DecodeHours(uint8_t value);
static uint8_t Ds3231_BcdToDecimal(uint8_t bcd);
static uint8_t Ds3231_DecimalToBcd(uint8_t decimal);

void Ds3231_Init(Ds3231 *clock, Ds3231Read read, Ds3231Write write)
{
    ASSERT(clock != NULL);
    ASSERT(read != NULL);
    ASSERT(write != NULL);

    clock->read = read;
    clock->write = write;
}

bool Ds3231_ReadDateTime(const Ds3231 *clock, Ds3231DateTime *dateTime)
{
    ASSERT(clock != NULL);
    ASSERT(clock->read != NULL);    // Ds3231_Init() was not called
    ASSERT(dateTime != NULL);

    uint8_t registers[DATE_TIME_REGISTER_COUNT];

    // All in one transfer: the clock holds the values still while it is read.
    // Separate reads around 22:00 could take 59 from 21:59 and 22 from 22:00
    if (!clock->read(REGISTER_SECONDS, registers, sizeof(registers))) {
        return false;
    }

    dateTime->seconds = Ds3231_BcdToDecimal(registers[REGISTER_SECONDS]);
    dateTime->minutes = Ds3231_BcdToDecimal(registers[REGISTER_MINUTES]);
    dateTime->hours = Ds3231_DecodeHours(registers[REGISTER_HOURS]);
    dateTime->weekday = registers[REGISTER_WEEKDAY];
    dateTime->day = Ds3231_BcdToDecimal(registers[REGISTER_DAY]);
    dateTime->month = Ds3231_BcdToDecimal(registers[REGISTER_MONTH] & MONTH_MASK);
    dateTime->year = (uint16_t)(FIRST_YEAR + Ds3231_BcdToDecimal(registers[REGISTER_YEAR]));

    return true;
}

bool Ds3231_SetDateTime(const Ds3231 *clock, const Ds3231DateTime *dateTime)
{
    ASSERT(clock != NULL);
    ASSERT(clock->read != NULL && clock->write != NULL);
    ASSERT(dateTime != NULL);

    const uint8_t command[] = {
        REGISTER_SECONDS,       // address of the first register, the values follow
        Ds3231_DecimalToBcd(dateTime->seconds),
        Ds3231_DecimalToBcd(dateTime->minutes),
        Ds3231_DecimalToBcd(dateTime->hours),
        dateTime->weekday,
        Ds3231_DecimalToBcd(dateTime->day),
        Ds3231_DecimalToBcd(dateTime->month),
        Ds3231_DecimalToBcd(dateTime->year - FIRST_YEAR)
    };

    // All in one transfer: writing the seconds restarts the current second, and the
    // other registers must be written before it ends
    if (!clock->write(command, sizeof(command))) {
        return false;
    }

    // Only after the time is written: if this fails, the time still counts as lost
    return Ds3231_ClearTimeLost(clock);
}

bool Ds3231_IsTimeLost(const Ds3231 *clock, bool *lost)
{
    ASSERT(clock != NULL);
    ASSERT(clock->read != NULL);
    ASSERT(lost != NULL);

    uint8_t status;

    if (!clock->read(REGISTER_STATUS, &status, 1U)) {
        return false;
    }

    *lost = (status & STATUS_OSF) != 0U;

    return true;
}

bool Ds3231_EnableSquareWave(const Ds3231 *clock)
{
    ASSERT(clock != NULL);
    ASSERT(clock->read != NULL && clock->write != NULL);

    uint8_t control;

    if (!clock->read(REGISTER_CONTROL, &control, 1U)) {
        return false;
    }

    control &= (uint8_t)~(CONTROL_INTCN | CONTROL_RATE_MASK);

    const uint8_t command[] = { REGISTER_CONTROL, control };

    return clock->write(command, sizeof(command));
}

static bool Ds3231_ClearTimeLost(const Ds3231 *clock)
{
    uint8_t status;

    if (!clock->read(REGISTER_STATUS, &status, 1U)) {
        return false;
    }

    status &= (uint8_t)~STATUS_OSF;

    const uint8_t command[] = { REGISTER_STATUS, status };

    return clock->write(command, sizeof(command));
}

static uint8_t Ds3231_DecodeHours(uint8_t value)
{
    if ((value & HOURS_12_MODE) == 0U) {
        return Ds3231_BcdToDecimal(value & HOURS_24_MASK);
    }

    // 12 AM is 0, 12 PM is 12
    uint8_t hours = Ds3231_BcdToDecimal(value & HOURS_12_MASK) % 12U;

    return (value & HOURS_PM) != 0U ? (uint8_t)(hours + 12U) : hours;
}

// BCD keeps a decimal digit in every 4 bits: 0x59 is 59
static uint8_t Ds3231_BcdToDecimal(uint8_t bcd)
{
    return (uint8_t)((bcd >> 4U) * 10U + (bcd & 0x0FU));
}

// 59 becomes 0x59
static uint8_t Ds3231_DecimalToBcd(uint8_t decimal)
{
    return (uint8_t)(((decimal / 10U) << 4U) | (decimal % 10U));
}
