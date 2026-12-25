/*
 * at24c32.c
 */

#include <stddef.h>
#include <string.h>
#include "at24c32.h"
#include "fault.h"

#define ADDRESS_SIZE        2U
#define READY_TIMEOUT_MS    20U     // the write cycle takes up to 10 ms (datasheet), twice that

static bool At24c32_WaitReady(At24c32 *eeprom);

void At24c32_Init(At24c32 *eeprom, At24c32WriteRead writeRead, At24c32Write write,
                  At24c32GetTimeMs getTimeMs)
{
    ASSERT(eeprom != NULL);
    ASSERT(writeRead != NULL);
    ASSERT(write != NULL);
    ASSERT(getTimeMs != NULL);

    eeprom->writeRead = writeRead;
    eeprom->write = write;
    eeprom->getTimeMs = getTimeMs;
    eeprom->busy = false;
}

bool At24c32_Read(At24c32 *eeprom, uint16_t address, uint8_t *data, uint32_t size)
{
    ASSERT(eeprom != NULL);
    ASSERT(eeprom->writeRead != NULL);
    ASSERT(data != NULL);
    ASSERT(size > 0U && size <= AT24C32_SIZE);
    ASSERT(address + size <= AT24C32_SIZE);

    if (!At24c32_WaitReady(eeprom)) {
        return false;
    }

    const uint8_t addressBytes[ADDRESS_SIZE] = { (uint8_t)(address >> 8), (uint8_t)address };

    return eeprom->writeRead(addressBytes, sizeof(addressBytes), data, size);
}

bool At24c32_Write(At24c32 *eeprom, uint16_t address, const uint8_t *data, uint32_t size)
{
    ASSERT(eeprom != NULL);
    ASSERT(eeprom->write != NULL);
    ASSERT(data != NULL);
    ASSERT(size > 0U && size <= AT24C32_PAGE_SIZE);
    ASSERT(address < AT24C32_SIZE);
    ASSERT(address % AT24C32_PAGE_SIZE + size <= AT24C32_PAGE_SIZE);

    if (!At24c32_WaitReady(eeprom)) {
        return false;
    }

    uint8_t buffer[ADDRESS_SIZE + AT24C32_PAGE_SIZE] = {
        (uint8_t)(address >> 8), (uint8_t)address
    };

    memcpy(&buffer[ADDRESS_SIZE], data, size);

    // Bytes accepted before a failure are programmed too
    eeprom->busy = true;

    return eeprom->write(buffer, ADDRESS_SIZE + size);
}

// Acknowledge polling: while the chip writes, it does not answer its address
static bool At24c32_WaitReady(At24c32 *eeprom)
{
    static const uint8_t probe[ADDRESS_SIZE] = { 0U, 0U };

    if (!eeprom->busy) {
        return true;
    }

    uint32_t startMs = eeprom->getTimeMs();

    while (eeprom->getTimeMs() - startMs < READY_TIMEOUT_MS) {
        if (eeprom->write(probe, sizeof(probe))) {
            eeprom->busy = false;
            return true;
        }
    }

    return false;
}
