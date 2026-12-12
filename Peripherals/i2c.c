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

static uint32_t I2c_DivideRoundUp(uint32_t value, uint32_t divider);
static bool I2c_WaitBusFree(const I2C_TypeDef *i2c);
static bool I2c_WaitFlag(const I2C_TypeDef *i2c, uint32_t flag);
static bool I2c_Transmit(I2C_TypeDef *i2c, uint8_t deviceAddress,
                         const uint8_t *data, uint32_t size);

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

static bool I2c_Transmit(I2C_TypeDef *i2c, uint8_t deviceAddress,
                         const uint8_t *data, uint32_t size)
{
    i2c->CR1 |= I2C_CR1_START;

    if (!I2c_WaitFlag(i2c, I2C_SR1_SB)) {
        return false;
    }

    i2c->DR = (uint32_t)deviceAddress << 1;     // bit 0 = 0: write

    if (!I2c_WaitFlag(i2c, I2C_SR1_ADDR)) {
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
