/*
 * board.c
 */

#include "board.h"
#include "gpio.h"
#include "pwm.h"
#include "tick.h"
#include "exti.h"
#include "timer.h"
#include "dma.h"
#include "fault.h"
#include "stm32f407xx.h"

#define GPIO_AF2_TIM3_4_5    2U     // AF2 = TIM3/TIM4/TIM5 on every pin that has them
#define LED_PWM_FREQUENCY_HZ 1000U
#define PERIODIC_TIMER       TIM2   // not usable for LEDs: its PSC/ARR serve the period
#define PATTERN_TIMER        TIM4   // the only timer wired to the LED pattern DMA

// NVIC priority, lower number = more urgent (SysTick_Config() uses 15, the lowest).
// One priority for every board event, so the handlers never preempt each other.
#define BOARD_EVENT_IRQ_PRIORITY  5U

// Board level is passed to the PWM driver as is
#if BOARD_LED_LEVEL_MAX != PWM_DUTY_MAX
#error "LED level scale must match PWM duty scale"
#endif

typedef struct {
    GpioPin pin;
    uint8_t af;
    TIM_TypeDef *timer;
    uint8_t channel;
} LedWiring;

// The whole LED wiring in one place: a new LED is one line here
// plus its name in BoardLed (and its timer in ledTimers if it is new)
static const LedWiring ledWiring[BOARD_LED_COUNT] = {
    [BOARD_LED_GREEN]    = { { GPIOD, 12U }, GPIO_AF2_TIM3_4_5, TIM4, 1U },  // PD12 - TIM4_CH1
    [BOARD_LED_ORANGE]   = { { GPIOD, 13U }, GPIO_AF2_TIM3_4_5, TIM4, 2U },  // PD13 - TIM4_CH2
    [BOARD_LED_RED]      = { { GPIOD, 14U }, GPIO_AF2_TIM3_4_5, TIM4, 3U },  // PD14 - TIM4_CH3
    [BOARD_LED_BLUE]     = { { GPIOD, 15U }, GPIO_AF2_TIM3_4_5, TIM4, 4U },  // PD15 - TIM4_CH4
    [BOARD_LED_EXTERNAL] = { { GPIOA,  1U }, GPIO_AF2_TIM3_4_5, TIM5, 2U },  // PA1  - TIM5_CH2
};

// Every timer used in ledWiring, each initialised once
static TIM_TypeDef *const ledTimers[] = { TIM4, TIM5 };

#define LED_TIMER_COUNT (sizeof(ledTimers) / sizeof(ledTimers[0]))

// TIM4_UP request = DMA1 Stream 6 Channel 2 (RM0090, DMA1 request mapping).
// The update event serves every TIM4 channel: only the destination CCRx differs.
static const DmaConfig ledPatternDma = {
    .stream = DMA1_Stream6,
    .channel = 2U,
    .itemSize = DMA_ITEM_16BIT,
    .mode = DMA_MODE_CIRCULAR,
};

static const GpioPin buttonPin = { GPIOA, 0U };  // PA0, active-high

// Rotary encoder: contacts close to GND, so the pins are pulled up
static const GpioPin encoderAPin = { GPIOE, 7U };    // PE7, EXTI line 7
static const GpioPin encoderBPin = { GPIOE, 8U };    // PE8, EXTI line 8

// Set by Board_XxxInit(). Without its init a part has no clock: register writes
// would be silently ignored, so the functions below check these instead.
static bool ledReady = false;
static bool buttonReady = false;
static bool encoderReady = false;

static void Board_EnableClocks(uint32_t ahb1, uint32_t apb1, uint32_t apb2);
static void Board_ResetPeripherals(void);

void Board_Init(void)
{
    Board_ResetPeripherals();
    Tick_Init();
}

void Board_LedInit(void)
{
    Board_EnableClocks(RCC_AHB1ENR_GPIOAEN          // external LED
                       | RCC_AHB1ENR_GPIODEN        // on-board LEDs
                       | RCC_AHB1ENR_DMA1EN,        // LED pattern
                       RCC_APB1ENR_TIM4EN           // on-board LED PWM
                       | RCC_APB1ENR_TIM5EN,        // external LED PWM
                       0U);

    for (uint32_t i = 0U; i < LED_TIMER_COUNT; i++) {
        Pwm_Init(ledTimers[i], LED_PWM_FREQUENCY_HZ);
    }

    for (uint32_t i = 0U; i < BOARD_LED_COUNT; i++) {
        const LedWiring *wiring = &ledWiring[i];

        ASSERT(wiring->timer != PERIODIC_TIMER);
        Pwm_EnableChannel(wiring->timer, wiring->channel);
        Gpio_Configure(wiring->pin, GPIO_ALTERNATE, GPIO_PULL_NONE, wiring->af);
    }

    for (uint32_t i = 0U; i < LED_TIMER_COUNT; i++) {
        Pwm_Start(ledTimers[i]);
    }

    ledReady = true;
}

void Board_LedSetLevel(BoardLed led, uint16_t level)
{
    ASSERT(ledReady);
    ASSERT(led < BOARD_LED_COUNT);
    Pwm_SetDuty(ledWiring[led].timer, ledWiring[led].channel, level);
}

void Board_LedStartPattern(BoardLed led, const uint16_t *levels, uint16_t count)
{
    ASSERT(ledReady);
    ASSERT(led < BOARD_LED_COUNT);
    ASSERT(ledWiring[led].timer == PATTERN_TIMER);

    volatile void *duty = Pwm_GetDutyAddress(PATTERN_TIMER, ledWiring[led].channel);

    Dma_StartToPeripheral(&ledPatternDma, duty, levels, count);
    Pwm_EnableDmaRequest(PATTERN_TIMER);
}

void Board_ButtonInit(void)
{
    // SYSCFG: EXTI port selection (EXTICR)
    Board_EnableClocks(RCC_AHB1ENR_GPIOAEN, 0U, RCC_APB2ENR_SYSCFGEN);
    Gpio_Configure(buttonPin, GPIO_INPUT, GPIO_PULL_DOWN, 0U);

    buttonReady = true;
}

bool Board_ButtonIsPressed(void)
{
    ASSERT(buttonReady);
    return Gpio_Read(buttonPin);
}

void Board_ButtonEnableEdgeInterrupt(BoardEventHandler onEdge)
{
    ASSERT(buttonReady);
    Exti_Configure(buttonPin, EXTI_EDGE_BOTH, BOARD_EVENT_IRQ_PRIORITY, onEdge);
}

void Board_EncoderInit(void)
{
    // SYSCFG: EXTI port selection (EXTICR)
    Board_EnableClocks(RCC_AHB1ENR_GPIOEEN, 0U, RCC_APB2ENR_SYSCFGEN);
    Gpio_Configure(encoderAPin, GPIO_INPUT, GPIO_PULL_UP, 0U);
    Gpio_Configure(encoderBPin, GPIO_INPUT, GPIO_PULL_UP, 0U);

    encoderReady = true;
}

void Board_EncoderEnableInterrupt(BoardEventHandler onChange)
{
    ASSERT(encoderReady);

    // Lines 7 and 8 share the EXTI9_5 vector
    Exti_Configure(encoderAPin, EXTI_EDGE_BOTH, BOARD_EVENT_IRQ_PRIORITY, onChange);
    Exti_Configure(encoderBPin, EXTI_EDGE_BOTH, BOARD_EVENT_IRQ_PRIORITY, onChange);
}

bool Board_EncoderChannelAIsHigh(void)
{
    ASSERT(encoderReady);
    return Gpio_Read(encoderAPin);
}

bool Board_EncoderChannelBIsHigh(void)
{
    ASSERT(encoderReady);
    return Gpio_Read(encoderBPin);
}

void Board_StartPeriodicEvent(uint32_t periodMs, BoardEventHandler onPeriod)
{
    Board_EnableClocks(0U, RCC_APB1ENR_TIM2EN, 0U);
    Timer_StartPeriodic(PERIODIC_TIMER, periodMs, BOARD_EVENT_IRQ_PRIORITY, onPeriod);
}

// Arguments: bits to add to AHB1ENR, APB1ENR and APB2ENR (0 = nothing)
static void Board_EnableClocks(uint32_t ahb1, uint32_t apb1, uint32_t apb2)
{
    RCC->AHB1ENR |= ahb1;
    RCC->APB1ENR |= apb1;
    RCC->APB2ENR |= apb2;

    // STM32F4 errata: the peripheral clock becomes active 2 bus cycles
    // after the enable bit is set, so an access right after it can be lost.
    // Reading the register back is the documented workaround
    // (HAL does the same in every __HAL_RCC_xxx_CLK_ENABLE()).
    (void)RCC->AHB1ENR;
    (void)RCC->APB1ENR;
    (void)RCC->APB2ENR;
}

// A debugger "core reset" restarts the CPU but leaves peripherals configured
// by the previous run. Resetting them guarantees their documented reset
// state, so drivers do not depend on what ran before - possibly another
// application. Works with the peripheral clocks off.
// GPIO ports are not reset: GPIOA also carries the SWD pins (PA13/PA14),
// and Gpio_Configure() sets every field of the pins it touches anyway.
// SYSCFG/EXTI are not reset either: Exti_Configure() rewrites its line.
static void Board_ResetPeripherals(void)
{
    uint32_t apb1 = RCC_APB1RSTR_TIM2RST | RCC_APB1RSTR_TIM4RST | RCC_APB1RSTR_TIM5RST;

    RCC->APB1RSTR |= apb1;
    RCC->APB1RSTR &= ~apb1;

    // A circular stream left running would keep writing into TIM4 CCRx
    RCC->AHB1RSTR |= RCC_AHB1RSTR_DMA1RST;
    RCC->AHB1RSTR &= ~RCC_AHB1RSTR_DMA1RST;
}
