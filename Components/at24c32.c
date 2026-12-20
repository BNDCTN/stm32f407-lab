/*
 * at24c32.c
 */

#include <stddef.h>
#include <string.h>
#include "at24c32.h"
#include "fault.h"

#define MEMORY_SIZE     4096U
#define PAGE_SIZE       32U
#define ADDRESS_SIZE    2U

void At24c32_Init(At24c32 *eeprom, At24c32WriteRead writeRead, At24c32Write write)
{
    ASSERT(eeprom != NULL);
    ASSERT(writeRead != NULL);
    ASSERT(write != NULL);

    eeprom->writeRead = writeRead;
    eeprom->write = write;
}

bool At24c32_Read(const At24c32 *eeprom, uint16_t address, uint8_t *data, uint32_t size)
{
    ASSERT(eeprom != NULL);
    ASSERT(eeprom->writeRead != NULL);
    ASSERT(data != NULL);
    ASSERT(size > 0U && size <= MEMORY_SIZE);
    ASSERT(address + size <= MEMORY_SIZE);

    const uint8_t addressBytes[ADDRESS_SIZE] = { (uint8_t)(address >> 8), (uint8_t)address };

    return eeprom->writeRead(addressBytes, sizeof(addressBytes), data, size);
}

bool At24c32_Write(const At24c32 *eeprom, uint16_t address, const uint8_t *data, uint32_t size)
{
    ASSERT(eeprom != NULL);
    ASSERT(eeprom->write != NULL);
    ASSERT(data != NULL);
    ASSERT(size > 0U && size <= PAGE_SIZE);
    ASSERT(address < MEMORY_SIZE);
    ASSERT(address % PAGE_SIZE + size <= PAGE_SIZE);

    uint8_t buffer[ADDRESS_SIZE + PAGE_SIZE] = { (uint8_t)(address >> 8), (uint8_t)address };

    memcpy(&buffer[ADDRESS_SIZE], data, size);

    return eeprom->write(buffer, ADDRESS_SIZE + size);
}
