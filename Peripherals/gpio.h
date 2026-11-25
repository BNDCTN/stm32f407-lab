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

// Configures a pin as push-pull, low speed.
// alternateFunction (AF0..AF15) is used only in GPIO_ALTERNATE mode.
void Gpio_Configure(GpioPin pin, GpioMode mode, GpioPull pull,
                    uint8_t alternateFunction);

bool Gpio_Read(GpioPin pin);

#endif /* GPIO_H_ */
