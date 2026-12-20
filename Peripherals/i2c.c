/*
 * i2c.c
 */

#include <stddef.h>
#include "i2c.h"
#include "bit_utils.h"
#include "fault.h"
#include "rcc.h"
#include "tick.h"

#define STANDARD_MODE_MAX_HZ    100000U
#define FAST_MODE_MAX_HZ        400000U

// Longest SCL rise time the I2C specification allows
#define STANDARD_MODE_RISE_NS   1000U
#define FAST_MODE_RISE_NS       300U

// Limits of CR2.FREQ (RM0090). Fast mode needs at least 4 MHz
#define PCLK_MIN_MHZ            2U
#define PCLK_FAST_MIN_MHZ       4U
#define PCLK_MAX_MHZ            42U

// Wait for one step, not for the whole transfer: one byte takes 0.09 ms at 100 kHz
#define STEP_TIMEOUT_MS         10U

// AF - no acknowledge, ARLO - lost the bus. BERR is left out on purpose: errata,
// a master may see a bus error that did not happen. A real one ends in a timeout.
#define ERROR_FLAGS             (I2C_SR1_AF | I2C_SR1_ARLO)

// Bit 0 of the address byte
#define DIRECTION_WRITE         0U
#define DIRECTION_READ          1U

static uint32_t I2c_DivideRoundUp(uint32_t value, uint32_t divider);
static bool I2c_WaitBusFree(const I2C_TypeDef *i2c);
static bool I2c_WaitFlag(const I2C_TypeDef *i2c, uint32_t flag);
static bool I2c_Start(I2C_TypeDef *i2c, uint8_t deviceAddress, uint32_t direction);
static bool I2c_Transmit(I2C_TypeDef *i2c, uint8_t deviceAddress,
                         const uint8_t *data, uint32_t size);
static bool I2c_Receive(I2C_TypeDef *i2c, uint8_t deviceAddress,
                        uint8_t *data, uint32_t size);
static bool I2c_ReceiveOne(I2C_TypeDef *i2c, uint8_t *data);
static bool I2c_ReceiveTwo(I2C_TypeDef *i2c, uint8_t *data);
static bool I2c_ReceiveMany(I2C_TypeDef *i2c, uint8_t *data, uint32_t size);
static bool I2c_ReceiveLastTwo(I2C_TypeDef *i2c, uint8_t *data);

void I2c_Init(I2C_TypeDef *i2c, uint32_t busHz)
{
    uint32_t pclkHz = Rcc_GetPclk1Hz();
    uint32_t pclkMHz = pclkHz / 1000000U;
    bool fastMode = busHz > STANDARD_MODE_MAX_HZ;

    ASSERT(busHz > 0U && busHz <= FAST_MODE_MAX_HZ);
    ASSERT(pclkMHz >= (fastMode ? PCLK_FAST_MIN_MHZ : PCLK_MIN_MHZ));
    ASSERT(pclkMHz <= PCLK_MAX_MHZ);

    uint32_t ccr;
    uint32_t riseNs;

    // Rounded up, so SCL is never faster than requested
    if (fastMode) {
        // SCL low = 2 * CCR, high = 1 * CCR: the period is 3 * CCR (DUTY = 0)
        ccr = I2c_DivideRoundUp(pclkHz, 3U * busHz) | I2C_CCR_FS;
        riseNs = FAST_MODE_RISE_NS;
    } else {
        // SCL low = high = CCR: the period is 2 * CCR
        ccr = I2c_DivideRoundUp(pclkHz, 2U * busHz);
        riseNs = STANDARD_MODE_RISE_NS;
    }

    ASSERT((ccr & I2C_CCR_CCR) == (ccr & ~I2C_CCR_FS));     // fits in 12 bits

    // CCR and TRISE can be written only while the peripheral is off
    i2c->CR1 &= ~I2C_CR1_PE;

    i2c->CR2 &= ~I2C_CR2_FREQ;
    i2c->CR2 |= pclkMHz;
    i2c->CCR = ccr;
    i2c->TRISE = pclkMHz * riseNs / 1000U + 1U;     // in PCLK1 periods, plus one

    i2c->OAR1 |= BIT(14);   // RM0090: software must keep this bit at 1
    i2c->CR1 |= I2C_CR1_PE;
}

bool I2c_Write(I2C_TypeDef *i2c, uint8_t deviceAddress,
               const uint8_t *data, uint32_t size)
{
    ASSERT(deviceAddress < 0x80U);
    ASSERT(data != NULL);
    ASSERT(size > 0U);
    ASSERT(__get_IPSR() == 0U);     // the tick may not advance in an interrupt

    if (!I2c_WaitBusFree(i2c)) {
        return false;
    }

    i2c->SR1 = ~ERROR_FLAGS;        // rc_w0: drop errors of the previous transfer

    bool sent = I2c_Transmit(i2c, deviceAddress, data, size);

    i2c->CR1 |= I2C_CR1_STOP;       // after an error too: it frees the bus

    return sent;
}

bool I2c_WriteRead(I2C_TypeDef *i2c, uint8_t deviceAddress,
                   const uint8_t *txData, uint32_t txSize,
                   uint8_t *rxData, uint32_t rxSize)
{
    ASSERT(deviceAddress < 0x80U);
    ASSERT(txData != NULL);
    ASSERT(txSize > 0U);
    ASSERT(rxData != NULL);
    ASSERT(rxSize > 0U);
    ASSERT(__get_IPSR() == 0U);     // the tick may not advance in an interrupt

    if (!I2c_WaitBusFree(i2c)) {
        return false;
    }

    i2c->SR1 = ~ERROR_FLAGS;        // rc_w0: drop errors of the previous transfer

    // No STOP in between: the second START is a repeated one
    bool received = I2c_Transmit(i2c, deviceAddress, txData, txSize)
                    && I2c_Receive(i2c, deviceAddress, rxData, rxSize);

    if (!received) {
        i2c->CR1 |= I2C_CR1_STOP;   // without it the bus stays busy forever
    }

    return received;
}

bool I2c_ReadBuffer(I2C_TypeDef *i2c, uint8_t deviceAddress,
                    uint8_t registerAddress, uint8_t *data, uint32_t size)
{
    return I2c_WriteRead(i2c, deviceAddress, &registerAddress, 1U, data, size);
}

bool I2c_ReadRegister(I2C_TypeDef *i2c, uint8_t deviceAddress,
                      uint8_t registerAddress, uint8_t *data)
{
    return I2c_ReadBuffer(i2c, deviceAddress, registerAddress, data, 1U);
}

// Sends START and the address. On success ADDR is still set: the bus waits
// (SCL is low) until the caller clears it by reading SR2
static bool I2c_Start(I2C_TypeDef *i2c, uint8_t deviceAddress, uint32_t direction)
{
    i2c->CR1 |= I2C_CR1_START;

    if (!I2c_WaitFlag(i2c, I2C_SR1_SB)) {
        return false;
    }

    i2c->DR = (uint32_t)deviceAddress << 1 | direction;

    return I2c_WaitFlag(i2c, I2C_SR1_ADDR);
}

static bool I2c_Transmit(I2C_TypeDef *i2c, uint8_t deviceAddress,
                         const uint8_t *data, uint32_t size)
{
    if (!I2c_Start(i2c, deviceAddress, DIRECTION_WRITE)) {
        return false;
    }

    (void)i2c->SR2;     // reading SR1 and then SR2 clears ADDR

    for (uint32_t i = 0U; i < size; i++) {
        if (!I2c_WaitFlag(i2c, I2C_SR1_TXE)) {
            return false;
        }

        i2c->DR = data[i];
    }

    // TXE only means that DR is empty, BTF - that the last byte has left the pins
    return I2c_WaitFlag(i2c, I2C_SR1_BTF);
}

// The master must answer the last byte with NACK and then send STOP. Hardware
// receives one byte ahead, so both have to be prepared in advance, and RM0090
// gives a separate sequence for one, two and more bytes.
// On success STOP is already requested
static bool I2c_Receive(I2C_TypeDef *i2c, uint8_t deviceAddress,
                        uint8_t *data, uint32_t size)
{
    if (!I2c_Start(i2c, deviceAddress, DIRECTION_READ)) {
        return false;
    }

    switch (size) {
    case 1U:
        return I2c_ReceiveOne(i2c, data);
    case 2U:
        return I2c_ReceiveTwo(i2c, data);
    default:
        return I2c_ReceiveMany(i2c, data, size);
    }
}

static bool I2c_ReceiveOne(I2C_TypeDef *i2c, uint8_t *data)
{
    i2c->CR1 &= ~(I2C_CR1_ACK | I2C_CR1_POS);

    // Clearing ADDR starts the byte, STOP must be requested before it ends.
    // An interrupt in between could take longer than that
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    (void)i2c->SR2;
    i2c->CR1 |= I2C_CR1_STOP;

    __set_PRIMASK(primask);

    if (!I2c_WaitFlag(i2c, I2C_SR1_RXNE)) {
        return false;
    }

    data[0] = (uint8_t)i2c->DR;

    return true;
}

static bool I2c_ReceiveTwo(I2C_TypeDef *i2c, uint8_t *data)
{
    // POS: the ACK bit is about the next byte, so NACK goes to the second one
    i2c->CR1 &= ~I2C_CR1_ACK;
    i2c->CR1 |= I2C_CR1_POS;
    (void)i2c->SR2;

    return I2c_ReceiveLastTwo(i2c, data);
}

static bool I2c_ReceiveMany(I2C_TypeDef *i2c, uint8_t *data, uint32_t size)
{
    uint32_t tail = size - 3U;      // the last three bytes are special

    i2c->CR1 &= ~I2C_CR1_POS;
    i2c->CR1 |= I2C_CR1_ACK;
    (void)i2c->SR2;

    for (uint32_t i = 0U; i < tail; i++) {
        if (!I2c_WaitFlag(i2c, I2C_SR1_RXNE)) {
            return false;
        }

        data[i] = (uint8_t)i2c->DR;
    }

    // Two bytes are received, the last one waits until DR is read:
    // the moment to prepare NACK for it
    if (!I2c_WaitFlag(i2c, I2C_SR1_BTF)) {
        return false;
    }

    i2c->CR1 &= ~I2C_CR1_ACK;
    data[tail] = (uint8_t)i2c->DR;

    return I2c_ReceiveLastTwo(i2c, &data[tail + 1U]);
}

// BTF: one byte is in DR, the other in the shift register, and SCL is held low.
// Nothing moves until DR is read, so interrupts do no harm here
static bool I2c_ReceiveLastTwo(I2C_TypeDef *i2c, uint8_t *data)
{
    if (!I2c_WaitFlag(i2c, I2C_SR1_BTF)) {
        return false;
    }

    i2c->CR1 |= I2C_CR1_STOP;

    data[0] = (uint8_t)i2c->DR;
    data[1] = (uint8_t)i2c->DR;

    return true;
}

// Returns false on a bus error (no acknowledge first of all) or on timeout
static bool I2c_WaitFlag(const I2C_TypeDef *i2c, uint32_t flag)
{
    uint32_t startMs = Tick_GetMs();

    while (Tick_GetMs() - startMs <= STEP_TIMEOUT_MS) {
        uint32_t status = i2c->SR1;

        if ((status & ERROR_FLAGS) != 0U) {
            return false;
        }

        if ((status & flag) != 0U) {
            return true;
        }
    }

    return false;
}

// The STOP of the previous transfer may still be on its way: CR1 must not be
// written until hardware clears the STOP bit (RM0090)
static bool I2c_WaitBusFree(const I2C_TypeDef *i2c)
{
    uint32_t startMs = Tick_GetMs();

    while (Tick_GetMs() - startMs <= STEP_TIMEOUT_MS) {
        if ((i2c->SR2 & I2C_SR2_BUSY) == 0U && (i2c->CR1 & I2C_CR1_STOP) == 0U) {
            return true;
        }
    }

    return false;
}

static uint32_t I2c_DivideRoundUp(uint32_t value, uint32_t divider)
{
    return (value + divider - 1U) / divider;
}
