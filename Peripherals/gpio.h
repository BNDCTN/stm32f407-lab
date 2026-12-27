/*
 * gpio.h
 *
 * GPIO pin configuration on top of raw registers.
 *
 * Hides: 2-bit MODER/OSPEEDR/PUPDR fields, the AFR[pin / 8] split
 * and read-modify-write masking.
 *
 * The caller must enable the port clock in RCC before configuring a pin.
 */

#ifndef GPIO_H_
#define GPIO_H_

#include <stdbool.h>
#include <stdint.h>
#include "stm32f407xx.h"

typedef struct {
    GPIO_TypeDef *port;
    uint8_t pin;            // 0..15
} GpioPin;

// Values match the MODER bit encoding
typedef enum {
    GPIO_INPUT     = 0U,
    GPIO_OUTPUT    = 1U,
    GPIO_ALTERNATE = 2U,
    GPIO_ANALOG    = 3U
} GpioMode;

// Values match the PUPDR bit encoding
typedef enum {
    GPIO_PULL_NONE = 0U,
    GPIO_PULL_UP   = 1U,
    GPIO_PULL_DOWN = 2U
} GpioPull;

// Values match the OTYPER bit encoding
typedef enum {
    GPIO_PUSH_PULL  = 0U,
    GPIO_OPEN_DRAIN = 1U
} GpioOutputType;

// Values match the OSPEEDR bit encoding
typedef enum {
    GPIO_SPEED_LOW       = 0U,
    GPIO_SPEED_MEDIUM    = 1U,
    GPIO_SPEED_HIGH      = 2U,
    GPIO_SPEED_VERY_HIGH = 3U
} GpioSpeed;

// Sets every field of the pin, nothing is kept from its previous configuration.
// outputType and speed matter only for GPIO_OUTPUT and GPIO_ALTERNATE: for an
// input pass GPIO_PUSH_PULL, GPIO_SPEED_LOW (the reset values).
// alternateFunction (AF0..AF15) is used only in GPIO_ALTERNATE mode.
void Gpio_Configure(GpioPin pin, GpioMode mode, GpioPull pull,
                    GpioOutputType outputType, GpioSpeed speed,
                    uint8_t alternateFunction);

bool Gpio_Read(GpioPin pin);

// Safe against interrupts that write other pins of the same port
void Gpio_Write(GpioPin pin, bool high);

#endif /* GPIO_H_ */
