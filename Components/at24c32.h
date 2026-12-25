/*
 * at24c32.h
 *
 * EEPROM AT24C32, 4096 bytes.
 *
 * Component: knows nothing about I2C, pins or the board. The caller gives two
 * functions that move bytes to and from the chip.
 *
 * Hides: the two-byte memory address and its byte order.
 *
 * After a write the chip is busy for up to 10 ms: the next read or write of the
 * same instance waits for it. Use one instance per chip.
 */

#ifndef AT24C32_H_
#define AT24C32_H_

#include <stdbool.h>
#include <stdint.h>

#define AT24C32_SIZE        4096U
#define AT24C32_PAGE_SIZE   32U

// Both return false if the chip did not answer
typedef bool (*At24c32Write)(const uint8_t *data, uint32_t size);

// Sends txData, then reads rxData without releasing the bus in between
typedef bool (*At24c32WriteRead)(const uint8_t *txData, uint32_t txSize,
                                 uint8_t *rxData, uint32_t rxSize);

typedef uint32_t (*At24c32GetTimeMs)(void);

// Fields are private: use only the functions below
typedef struct {
    At24c32WriteRead writeRead;
    At24c32Write write;
    At24c32GetTimeMs getTimeMs;
    bool busy;
} At24c32;

void At24c32_Init(At24c32 *eeprom, At24c32WriteRead writeRead, At24c32Write write,
                  At24c32GetTimeMs getTimeMs);

// address: 0..4095, the first byte in the memory.
// Returns false if the chip did not answer
bool At24c32_Read(At24c32 *eeprom, uint16_t address, uint8_t *data, uint32_t size);

// The same, but the data must stay inside one 32-byte page (ASSERT)
bool At24c32_Write(At24c32 *eeprom, uint16_t address, const uint8_t *data, uint32_t size);

#endif /* AT24C32_H_ */
