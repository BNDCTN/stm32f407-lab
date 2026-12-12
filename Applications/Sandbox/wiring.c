/*
 * wiring.c - Sandbox
 */

#include "wiring.h"
#include "exti.h"
#include "fault.h"
#include "gpio.h"
#include "pwm.h"
#include "rcc.h"
#include "stm32f407xx.h"

#define GPIO_AF2_TIM3_4_5       2U
#define DIMMER_TIMER            TIM5
#define DIMMER_CHANNEL          2U
#define DIMMER_PWM_FREQUENCY_HZ 1000U

// Level is passed to the PWM driver as is
#if BOARD_LED_LEVEL_MAX != PWM_DUTY_MAX
#error "LED level scale must match PWM duty scale"
#endif

static const GpioPin dimmerPin = { GPIOA, 1U };      // PA1 - TIM5_CH2

// Encoder contacts close to GND, so the pins are pulled up
static const GpioPin encoderAPin = { GPIOE, 7U };    // PE7, EXTI line 7
static const GpioPin encoderBPin = { GPIOE, 8U };    // PE8, EXTI line 8

static bool dimmerReady = false;
static bool encoderReady = false;

void Wiring_DimmerLedInit(void)
{
    Rcc_EnableClocks(RCC_AHB1ENR_GPIOAEN, RCC_APB1ENR_TIM5EN, 0U);
    Rcc_ResetApb1(RCC_APB1RSTR_TIM5RST);

    Pwm_Init(DIMMER_TIMER, DIMMER_PWM_FREQUENCY_HZ);
    Pwm_EnableChannel(DIMMER_TIMER, DIMMER_CHANNEL);
    Gpio_Configure(dimmerPin, GPIO_ALTERNATE, GPIO_PULL_NONE,
                   GPIO_PUSH_PULL, GPIO_SPEED_LOW, GPIO_AF2_TIM3_4_5);
    Pwm_Start(DIMMER_TIMER);

    dimmerReady = true;
}

void Wiring_DimmerLedSetLevel(uint16_t level)
{
    ASSERT(dimmerReady);
    Pwm_SetDuty(DIMMER_TIMER, DIMMER_CHANNEL, level);
}

void Wiring_EncoderInit(void)
{
    // SYSCFG: EXTI port selection (EXTICR)
    Rcc_EnableClocks(RCC_AHB1ENR_GPIOEEN, 0U, RCC_APB2ENR_SYSCFGEN);
    Gpio_Configure(encoderAPin, GPIO_INPUT, GPIO_PULL_UP,
                   GPIO_PUSH_PULL, GPIO_SPEED_LOW, 0U);
    Gpio_Configure(encoderBPin, GPIO_INPUT, GPIO_PULL_UP,
                   GPIO_PUSH_PULL, GPIO_SPEED_LOW, 0U);

    encoderReady = true;
}

void Wiring_EncoderEnableInterrupt(BoardEventHandler onChange)
{
    ASSERT(encoderReady);

    // Lines 7 and 8 share the EXTI9_5 vector
    Exti_Configure(encoderAPin, EXTI_EDGE_BOTH, BOARD_EVENT_IRQ_PRIORITY, onChange);
    Exti_Configure(encoderBPin, EXTI_EDGE_BOTH, BOARD_EVENT_IRQ_PRIORITY, onChange);
}

bool Wiring_EncoderChannelAIsHigh(void)
{
    ASSERT(encoderReady);
    return Gpio_Read(encoderAPin);
}

bool Wiring_EncoderChannelBIsHigh(void)
{
    ASSERT(encoderReady);
    return Gpio_Read(encoderBPin);
}
