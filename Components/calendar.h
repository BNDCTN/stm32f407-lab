/*
 * calendar.h
 *
 * Date calculations for the years 2000..2099, the range of the DS3231.
 */

#ifndef CALENDAR_H_
#define CALENDAR_H_

#include <stdint.h>

// month is 1..12
uint8_t Calendar_DaysInMonth(uint16_t year, uint8_t month);

uint32_t Calendar_DaysSince2000(uint16_t year, uint8_t month, uint8_t day);

// 1 is Monday, 7 is Sunday
uint8_t Calendar_Weekday(uint16_t year, uint8_t month, uint8_t day);

#endif /* CALENDAR_H_ */
