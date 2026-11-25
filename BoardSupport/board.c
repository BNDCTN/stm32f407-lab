/*
 * board.c
 */

#include "board.h"
#include "gpio.h"
#include "pwm.h"
#include "tick.h"
#include "fault.h"
#include "stm32f407xx.h"

#define GPIO_AF2_TIM4        2U
#define LED_PWM_TIMER        TIM4
#define LED_PWM_FREQUENCY_HZ 1000U

// Board level is passed to the PWM driver as is
#if BOARD_LED_LEVEL_MAX != PWM_DUTY_MAX
#error "LED level scale must match PWM duty scale"
#endif

typedef struct {
    GpioPin pin;
    uint8_t pwmChannel;
} LedWiring;

// The whole board wiring in one place
static const LedWiring ledWiring[BOARD_LED_COUNT] = {
    [BOARD_LED_GREEN]  	= { .pin = { GPIOD, 12U }, .pwmChannel = 1U },  // PD12 - TIM4_CH1
    [BOARD_LED_ORANGE] 	= { .pin = { GPIOD, 13U }, .pwmChannel = 2U },  // PD13 - TIM4_CH2
	[BOARD_LED_RED]	   	= { .pin = { GPIOD, 14U }, .pwmChannel = 3U },  // PD14 - TIM4_CH3
	[BOARD_LED_BLUE]	= { .pin = { GPIOD, 15U }, .pwmChannel = 4U },  // PD14 - TIM4_CH4
};

static const GpioPin buttonPin = { GPIOA, 0U };  // PA0, active-high

static void Board_InitClocks(void);
static void Board_ResetPeripherals(void);
static void Board_InitLeds(void);
static void Board_InitButton(void);

void Board_Init(void)
{
    Board_InitClocks();
    Board_ResetPeripherals();
    Board_InitLeds();
    Board_InitButton();
    Tick_Init();
}

void Board_LedSetLevel(BoardLed led, uint16_t level)
{
    ASSERT(led < BOARD_LED_COUNT);
    Pwm_SetDuty(LED_PWM_TIMER, ledWiring[led].pwmChannel, level);
}

bool Board_ButtonIsPressed(void)
{
    return Gpio_Read(buttonPin);
}

static void Board_InitClocks(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN     // button
                 |  RCC_AHB1ENR_GPIODEN;    // LEDs
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;     // LED PWM

    // STM32F4 errata: the peripheral clock becomes active 2 bus cycles
    // after the enable bit is set, so an access right after it can be lost.
    // Reading the register back is the documented workaround
    // (HAL does the same in every __HAL_RCC_xxx_CLK_ENABLE()).
    (void)RCC->AHB1ENR;
    (void)RCC->APB1ENR;
}

// A debugger "core reset" restarts the CPU but leaves peripherals configured
// by the previous run. Resetting the timer guarantees its documented reset
// state, so drivers do not depend on what ran before.
// GPIO ports are not reset: GPIOA also carries the SWD pins (PA13/PA14),
// and Gpio_Configure() sets every field of the pins it touches anyway.
static void Board_ResetPeripherals(void)
{
    RCC->APB1RSTR |= RCC_APB1RSTR_TIM4RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_TIM4RST;
}

static void Board_InitLeds(void)
{
    Pwm_Init(LED_PWM_TIMER, LED_PWM_FREQUENCY_HZ);

    for (uint32_t i = 0U; i < BOARD_LED_COUNT; i++) {
        Pwm_EnableChannel(LED_PWM_TIMER, ledWiring[i].pwmChannel);
        Gpio_Configure(ledWiring[i].pin, GPIO_ALTERNATE, GPIO_PULL_NONE, GPIO_AF2_TIM4);
    }

    Pwm_Start(LED_PWM_TIMER);
}

static void Board_InitButton(void)
{
    Gpio_Configure(buttonPin, GPIO_INPUT, GPIO_PULL_DOWN, 0U);
}
