/*
 * gpio.c
 */

#include "gpio.h"
#include "bit_utils.h"
#include "fault.h"

void Gpio_Configure(GpioPin pin, GpioMode mode, GpioPull pull,
                    GpioOutputType outputType, GpioSpeed speed,
                    uint8_t alternateFunction)
{
    // pin >= 16 would make the shifts below undefined behaviour
    ASSERT(pin.port != 0);
    ASSERT(pin.pin < 16U);
    ASSERT(outputType <= GPIO_OPEN_DRAIN);
    ASSERT(speed <= GPIO_SPEED_VERY_HIGH);
    ASSERT(alternateFunction < 16U);

    GPIO_TypeDef *gpio = pin.port;
    uint32_t fieldShift = pin.pin * 2U;     // 2-bit fields

    // Select the alternate function BEFORE switching the pin to AF mode,
    // so the pin never drives a wrong peripheral for a moment.
    if (mode == GPIO_ALTERNATE) {
        uint32_t afrIndex = pin.pin / 8U;
        uint32_t afrShift = (pin.pin % 8U) * 4U;

        gpio->AFR[afrIndex] &= ~(0xFUL << afrShift);
        gpio->AFR[afrIndex] |= (uint32_t)alternateFunction << afrShift;
    }

    // Output type
    gpio->OTYPER &= ~BIT(pin.pin);
    gpio->OTYPER |= (uint32_t)outputType << pin.pin;

    // Output speed
    gpio->OSPEEDR &= ~(3UL << fieldShift);
    gpio->OSPEEDR |= (uint32_t)speed << fieldShift;

    // Pull-up / pull-down
    gpio->PUPDR &= ~(3UL << fieldShift);
    gpio->PUPDR |= (uint32_t)pull << fieldShift;

    // Mode last: the pin starts working only when fully configured
    gpio->MODER &= ~(3UL << fieldShift);
    gpio->MODER |= (uint32_t)mode << fieldShift;
}

bool Gpio_Read(GpioPin pin)
{
    ASSERT(pin.pin < 16U);
    return (pin.port->IDR & BIT(pin.pin)) != 0U;
}

void Gpio_Write(GpioPin pin, bool high)
{
    ASSERT(pin.pin < 16U);

    // BSRR: the low half sets a pin, the high half resets it
    pin.port->BSRR = high ? BIT(pin.pin) : BIT(pin.pin + 16U);
}
