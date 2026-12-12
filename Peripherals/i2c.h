/*
 * i2c.h
 *
 * Blocking I2C master, transmit only.
 * Knows nothing about displays or sensors: it only sends bytes to an address.
 *
 * Hides: CCR/TRISE calculation for both speed modes, the order of SR1/SR2
 * accesses that clears the flags, NACK handling and timeouts.
 *
 * Contract:
 *   - The caller enables the I2C clock in RCC and configures SCL/SDA
 *     (alternate function, open-drain) before I2c_Init().
 *   - The bus needs pull-up resistors, usually they are on the module.
 *   - Timeouts use the system tick: call Tick_Init() first, and do not call
 *     I2c_Write() from an interrupt (ASSERT).
 *   - Not supported: reading, 10-bit addresses, several masters, DMA.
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

#endif /* I2C_H_ */
