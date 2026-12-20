/*
 * i2c.h
 *
 * Blocking I2C master.
 * Knows nothing about displays or sensors: it only moves bytes to and
 * from an address.
 *
 * Hides: CCR/TRISE calculation for both speed modes, the order of SR1/SR2
 * accesses that clears the flags, when to prepare NACK and STOP while reading,
 * and timeouts.
 *
 * Contract:
 *   - The caller enables the I2C clock in RCC and configures SCL/SDA
 *     (alternate function, open-drain) before I2c_Init().
 *   - The bus needs pull-up resistors, usually they are on the module.
 *   - Timeouts use the system tick: call Tick_Init() first, and do not write
 *     or read from an interrupt (ASSERT).
 *   - Not supported: 10-bit addresses, several masters, DMA.
 */

#ifndef I2C_H_
#define I2C_H_

#include <stdbool.h>
#include <stdint.h>
#include "stm32f407xx.h"

// busHz: SCL frequency, the highest one the bus may reach.
//   up to 100000 - Standard mode
//   up to 400000 - Fast mode, the device must support it
void I2c_Init(I2C_TypeDef *i2c, uint32_t busHz);

// Sends START, the address, the whole buffer and STOP. Returns when done.
// deviceAddress: 7-bit, not shifted (for example 0x3C)
// Returns false if the device did not answer or the bus is stuck.
bool I2c_Write(I2C_TypeDef *i2c, uint8_t deviceAddress,
               const uint8_t *data, uint32_t size);

// Sends txData, then reads rxData after a repeated START, so the bus is not released
// in between. Returns false like I2c_Write(); rxData may then be partly filled.
bool I2c_WriteRead(I2C_TypeDef *i2c, uint8_t deviceAddress,
                   const uint8_t *txData, uint32_t txSize,
                   uint8_t *rxData, uint32_t rxSize);

// Reads size bytes from the registers of the device, starting with registerAddress.
// The device must move to the next register by itself, as most of them do.
// Returns false like I2c_WriteRead().
bool I2c_ReadBuffer(I2C_TypeDef *i2c, uint8_t deviceAddress,
                    uint8_t registerAddress, uint8_t *data, uint32_t size);

// The same for one register
bool I2c_ReadRegister(I2C_TypeDef *i2c, uint8_t deviceAddress,
                      uint8_t registerAddress, uint8_t *data);

#endif /* I2C_H_ */
