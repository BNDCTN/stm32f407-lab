/*
 * crc16.c
 */

#include <stdbool.h>
#include <stddef.h>
#include "crc16.h"
#include "fault.h"

#define POLYNOMIAL      0x1021U
#define INITIAL_VALUE   0xFFFFU

uint16_t Crc16_Calculate(const void *data, uint32_t size)
{
    ASSERT(data != NULL);

    const uint8_t *bytes = data;
    uint16_t crc = INITIAL_VALUE;

    for (uint32_t i = 0U; i < size; i++) {
        crc ^= (uint16_t)(bytes[i] << 8U);

        for (uint32_t bit = 0U; bit < 8U; bit++) {
            bool carry = (crc & 0x8000U) != 0U;

            crc = (uint16_t)(crc << 1U);

            if (carry) {
                crc ^= POLYNOMIAL;
            }
        }
    }

    return crc;
}
