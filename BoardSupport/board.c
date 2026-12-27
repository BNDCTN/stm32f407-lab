/*
 * board.c
 */

#include <stddef.h>
#include "board.h"
#include "gpio.h"
#include "pwm.h"
#include "tick.h"
#include "exti.h"
#include "timer.h"
#include "dma.h"
#include "rcc.h"
#include "fault.h"
#include "stm32f407xx.h"

#define GPIO_AF2_TIM3_4_5    2U     // AF2 = TIM3/TIM4/TIM5 on every pin that has them
#define LED_PWM_FREQUENCY_HZ 1000U
#define LED_TIMER            TIM4   // PWM of all four LEDs, its update event drives the DMA
#define PERIODIC_TIMER       TIM2

// Board level is passed to the PWM driver as is
#if BOARD_LED_LEVEL_MAX != PWM_DUTY_MAX
#error "LED level scale must match PWM duty scale"
#endif

typedef struct {
    GpioPin pin;
    uint8_t channel;    // of LED_TIMER
} LedWiring;

static const LedWiring ledWiring[BOARD_LED_COUNT] = {
    [BOARD_LED_GREEN]  = { { GPIOD, 12U }, 1U },     // PD12 - TIM4_CH1
    [BOARD_LED_ORANGE] = { { GPIOD, 13U }, 2U },     // PD13 - TIM4_CH2
    [BOARD_LED_RED]    = { { GPIOD, 14U }, 3U },     // PD14 - TIM4_CH3
    [BOARD_LED_BLUE]   = { { GPIOD, 15U }, 4U },     // PD15 - TIM4_CH4
};

// TIM4_UP request = DMA1 Stream 6 Channel 2 (RM0090, DMA1 request mapping).
// The update event serves every TIM4 channel: only the destination CCRx differs.
static const DmaConfig ledPatternDma = {
    .stream = DMA1_Stream6,
    .channel = 2U,
    .itemSize = DMA_ITEM_16BIT,
    .mode = DMA_MODE_CIRCULAR,
};

static const GpioPin buttonPin = { GPIOA, 0U };  // PA0, active-high

// Set by Board_XxxInit(). Without its init a part has no clock: register writes
// would be silently ignored, so the functions below check these instead.
static bool ledReady = false;
static bool buttonReady = false;

static void Board_ResetPeripherals(void);

bool Board_StartMaxClock(void)
{
    return Rcc_StartPll168MHz();
}

void Board_Init(void)
{
    Board_ResetPeripherals();
    Tick_Init();
}

void Board_LedInit(void)
{
    Rcc_EnableClocks(RCC_AHB1ENR_GPIODEN | RCC_AHB1ENR_DMA1EN,
                     RCC_APB1ENR_TIM4EN, 0U);

    Pwm_Init(LED_TIMER, LED_PWM_FREQUENCY_HZ);

    for (uint32_t i = 0U; i < BOARD_LED_COUNT; i++) {
        Pwm_EnableChannel(LED_TIMER, ledWiring[i].channel);
        Gpio_Configure(ledWiring[i].pin, GPIO_ALTERNATE, GPIO_PULL_NONE,
                       GPIO_PUSH_PULL, GPIO_SPEED_LOW, GPIO_AF2_TIM3_4_5);
    }

    Pwm_Start(LED_TIMER);

    ledReady = true;
}

void Board_LedSetLevel(BoardLed led, uint16_t level)
{
    ASSERT(ledReady);
    ASSERT(led < BOARD_LED_COUNT);
    Pwm_SetDuty(LED_TIMER, ledWiring[led].channel, level);
}

void Board_LedStartPattern(BoardLed led, const uint16_t *levels, uint16_t count)
{
    ASSERT(ledReady);
    ASSERT(led < BOARD_LED_COUNT);

    volatile void *duty = Pwm_GetDutyAddress(LED_TIMER, ledWiring[led].channel);

    Dma_StartToPeripheral(&ledPatternDma, duty, levels, count);
    Pwm_EnableDmaRequest(LED_TIMER);
}

uint32_t Board_WaitEvents(volatile uint32_t *pending)
{
    ASSERT(pending != NULL);
    ASSERT(__get_IPSR() == 0U);
    ASSERT(__get_PRIMASK() == 0U);

    // Interrupts off: an event between the check and WFI would wait for the next wake-up
    __disable_irq();

    while (*pending == 0U) {
        __WFI();
        __enable_irq();
        __ISB();            // the pending handler runs here, before the next line
        __disable_irq();
    }

    uint32_t events = *pending;
    *pending = 0U;
    __enable_irq();

    return events;
}

uint32_t Board_TakeCount(volatile uint32_t *count)
{
    ASSERT(count != NULL);
    ASSERT(__get_IPSR() == 0U);

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    uint32_t taken = *count;
    *count = 0U;

    __set_PRIMASK(primask);

    return taken;
}

void Board_ButtonInit(void)
{
    // SYSCFG: EXTI port selection (EXTICR)
    Rcc_EnableClocks(RCC_AHB1ENR_GPIOAEN, 0U, RCC_APB2ENR_SYSCFGEN);
    Gpio_Configure(buttonPin, GPIO_INPUT, GPIO_PULL_DOWN,
                   GPIO_PUSH_PULL, GPIO_SPEED_LOW, 0U);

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

void Board_StartPeriodicEvent(uint32_t periodMs, BoardEventHandler onPeriod)
{
    Rcc_EnableClocks(0U, RCC_APB1ENR_TIM2EN, 0U);
    Timer_StartPeriodic(PERIODIC_TIMER, periodMs, BOARD_EVENT_IRQ_PRIORITY, onPeriod);
}

void Board_WaitMs(uint32_t ms)
{
    ASSERT(__get_IPSR() == 0U);     // the tick may not advance in an interrupt

    uint32_t startMs = Tick_GetMs();

    // "<=": the first millisecond may be almost over
    while (Tick_GetMs() - startMs <= ms) {
    }
}

// A debugger "core reset" restarts the CPU but leaves peripherals configured
// by the previous run. Resetting them guarantees their documented reset
// state, so drivers do not depend on what ran before - possibly another
// application. Only what this file uses: wiring.c resets its own peripherals.
// GPIO ports are not reset: GPIOA also carries the SWD pins (PA13/PA14),
// and Gpio_Configure() sets every field of the pins it touches anyway.
// SYSCFG/EXTI are not reset either: Exti_Configure() rewrites its line.
static void Board_ResetPeripherals(void)
{
    Rcc_ResetApb1(RCC_APB1RSTR_TIM2RST | RCC_APB1RSTR_TIM4RST);

    // A circular stream left running would keep writing into TIM4 CCRx
    RCC->AHB1RSTR |= RCC_AHB1RSTR_DMA1RST;
    RCC->AHB1RSTR &= ~RCC_AHB1RSTR_DMA1RST;
}
