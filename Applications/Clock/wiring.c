/*
 * wiring.c - Clock
 */

#include "wiring.h"
#include "fault.h"
#include "gpio.h"
#include "i2c.h"
#include "rcc.h"
#include "stm32f407xx.h"

#define GPIO_AF4_I2C1_2_3    4U
#define DISPLAY_I2C          I2C1
#define DISPLAY_I2C_BUS_HZ   400000U
#define DISPLAY_I2C_ADDRESS  0x3CU  // 7-bit, some modules have 0x3D

// Not PB6 and PB9: on this board they go to the audio codec
static const GpioPin displaySclPin = { GPIOB, 8U };  // PB8 - I2C1_SCL
static const GpioPin displaySdaPin = { GPIOB, 7U };  // PB7 - I2C1_SDA

static bool displayReady = false;

void Wiring_DisplayInit(void)
{
    Rcc_EnableClocks(RCC_AHB1ENR_GPIOBEN, RCC_APB1ENR_I2C1EN, 0U);
    Rcc_ResetApb1(RCC_APB1RSTR_I2C1RST);

    // No internal pull-ups: the module has its own resistors
    Gpio_Configure(displaySclPin, GPIO_ALTERNATE, GPIO_PULL_NONE,
                   GPIO_OPEN_DRAIN, GPIO_SPEED_HIGH, GPIO_AF4_I2C1_2_3);
    Gpio_Configure(displaySdaPin, GPIO_ALTERNATE, GPIO_PULL_NONE,
                   GPIO_OPEN_DRAIN, GPIO_SPEED_HIGH, GPIO_AF4_I2C1_2_3);

    I2c_Init(DISPLAY_I2C, DISPLAY_I2C_BUS_HZ);

    displayReady = true;
}

bool Wiring_DisplayWrite(const uint8_t *data, uint32_t size)
{
    ASSERT(displayReady);
    return I2c_Write(DISPLAY_I2C, DISPLAY_I2C_ADDRESS, data, size);
}
