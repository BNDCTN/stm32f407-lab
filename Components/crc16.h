/*
 * crc16.h
 *
 * CRC-16/CCITT-FALSE: shows whether stored or received data was damaged.
 */

#ifndef CRC16_H_
#define CRC16_H_

#include <stdint.h>

uint16_t Crc16_Calculate(const void *data, uint32_t size);

#endif /* CRC16_H_ */
