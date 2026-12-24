/*
 * wiring.c - Clock
 */

#include "wiring.h"
#include "bit_utils.h"
#include "fault.h"
#include "gpio.h"
#include "exti.h"
#include "i2c.h"
#include "rcc.h"
#include "tick.h"
#include "pwm.h"
#include "dma.h"
#include "counter.h"
#include "stm32f407xx.h"

#define GPIO_AF2_TIM3_4_5    2U
#define GPIO_AF4_I2C1_2_3    4U
#define SIGNAL_TIM           TIM3
#define SIGNAL_TIM_CH        2U
#define SIGNAL_PWM_HZ        1000U
#define STOPWATCH_TIM        TIM5
#define STOPWATCH_TICK_HZ    10000U  // not 1 kHz: with a faster clock it would not fit the PSC
#define STOPWATCH_TICKS_PER_MS  (STOPWATCH_TICK_HZ / 1000U)
#define DEVICES_I2C          I2C1
#define DEVICES_I2C_BUS_HZ   400000U
#define DISPLAY_I2C_ADDRESS  0x3CU  // 7-bit, some modules have 0x3D
#define CLOCK_I2C_ADDRESS    0x68U  // 7-bit, the DS3231 has no other
#define SENSOR_I2C_ADDRESS   0x76U  // 7-bit, some modules have 0x77
#define STORAGE_I2C_ADDRESS  0x57U  // 7-bit, the EEPROM on the DS3231 module
#define BUS_RELEASE_CLOCKS   9U     // 8 data bits + acknowledge

// One bus for the display, the clock, the sensor and the EEPROM.
// Not PB6 and PB9: on this board they go to the audio codec
static const GpioPin sclPin = { GPIOB, 8U };  // PB8 - I2C1_SCL
static const GpioPin sdaPin = { GPIOB, 7U };  // PB7 - I2C1_SDA
static const GpioPin clockSqwPin = { GPIOE, 9U };  // PE9 - DS3231 INT/SQW, 1 Hz

// Encoder contacts close to GND, so the pins are pulled up
static const GpioPin encoderAPin = { GPIOE, 7U };       // PE7
static const GpioPin encoderBPin = { GPIOE, 8U };       // PE8
static const GpioPin encoderButtonPin = { GPIOE, 10U }; // PE10

// PA7 also goes to the accelerometer (SPI1_MOSI)
static const GpioPin signalPin = { GPIOA, 7U };  // PA7 - TIM3_CH2

static const DmaConfig signalDma = {
    .stream = DMA1_Stream2,
    .channel = 5U,          // TIM3_UP
    .itemSize = DMA_ITEM_16BIT,
};

static bool devicesReady = false;
static bool encoderReady = false;
static bool signalReady = false;
static bool stopwatchReady = false;

static void Wiring_ReleaseBus(void);
static void Wiring_WaitMs(uint32_t ms);

void Wiring_DevicesInit(void)
{
    // SYSCFG: EXTI port selection (EXTICR)
    Rcc_EnableClocks(
        RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOEEN,
        RCC_APB1ENR_I2C1EN,
        RCC_APB2ENR_SYSCFGEN
    );
    Rcc_ResetApb1(RCC_APB1RSTR_I2C1RST);
    Wiring_ReleaseBus();

    // No internal pull-ups: the modules have their own resistors
    Gpio_Configure(sclPin, GPIO_ALTERNATE, GPIO_PULL_NONE,
                   GPIO_OPEN_DRAIN, GPIO_SPEED_HIGH, GPIO_AF4_I2C1_2_3);
    Gpio_Configure(sdaPin, GPIO_ALTERNATE, GPIO_PULL_NONE,
                   GPIO_OPEN_DRAIN, GPIO_SPEED_HIGH, GPIO_AF4_I2C1_2_3);

    // SQW is open-drain: the clock only pulls it low, the pull-up makes it high
    Gpio_Configure(clockSqwPin, GPIO_INPUT, GPIO_PULL_UP,
                   GPIO_PUSH_PULL, GPIO_SPEED_LOW, 0U);

    I2c_Init(DEVICES_I2C, DEVICES_I2C_BUS_HZ);

    devicesReady = true;
}

bool Wiring_DisplayWrite(const uint8_t *data, uint32_t size)
{
    ASSERT(devicesReady);
    return I2c_Write(DEVICES_I2C, DISPLAY_I2C_ADDRESS, data, size);
}

bool Wiring_ClockWrite(const uint8_t *data, uint32_t size)
{
    ASSERT(devicesReady);
    return I2c_Write(DEVICES_I2C, CLOCK_I2C_ADDRESS, data, size);
}

bool Wiring_ClockRead(uint8_t registerAddress, uint8_t *data, uint32_t size)
{
    ASSERT(devicesReady);
    return I2c_ReadBuffer(DEVICES_I2C, CLOCK_I2C_ADDRESS, registerAddress, data, size);
}

bool Wiring_SensorWrite(const uint8_t *data, uint32_t size)
{
    ASSERT(devicesReady);
    return I2c_Write(DEVICES_I2C, SENSOR_I2C_ADDRESS, data, size);
}

bool Wiring_SensorRead(uint8_t registerAddress, uint8_t *data, uint32_t size)
{
    ASSERT(devicesReady);
    return I2c_ReadBuffer(DEVICES_I2C, SENSOR_I2C_ADDRESS, registerAddress, data, size);
}

bool Wiring_StorageWrite(const uint8_t *data, uint32_t size)
{
    ASSERT(devicesReady);
    return I2c_Write(DEVICES_I2C, STORAGE_I2C_ADDRESS, data, size);
}

bool Wiring_StorageWriteRead(const uint8_t *txData, uint32_t txSize,
                             uint8_t *rxData, uint32_t rxSize)
{
    ASSERT(devicesReady);
    return I2c_WriteRead(DEVICES_I2C, STORAGE_I2C_ADDRESS, txData, txSize, rxData, rxSize);
}

void Wiring_ClockEnableInterrupt(BoardEventHandler onTick)
{
    ASSERT(devicesReady);

    // The DS3231 changes the seconds on the falling edge of SQW
    Exti_Configure(clockSqwPin, EXTI_EDGE_FALLING, BOARD_EVENT_IRQ_PRIORITY, onTick);
}

void Wiring_EncoderInit(void)
{
    // SYSCFG: EXTI port selection (EXTICR)
    Rcc_EnableClocks(RCC_AHB1ENR_GPIOEEN, 0U, RCC_APB2ENR_SYSCFGEN);

    Gpio_Configure(encoderAPin, GPIO_INPUT, GPIO_PULL_UP, GPIO_PUSH_PULL, GPIO_SPEED_LOW, 0U);
    Gpio_Configure(encoderBPin, GPIO_INPUT, GPIO_PULL_UP, GPIO_PUSH_PULL, GPIO_SPEED_LOW, 0U);
    Gpio_Configure(encoderButtonPin, GPIO_INPUT, GPIO_PULL_UP, GPIO_PUSH_PULL, GPIO_SPEED_LOW, 0U);

    encoderReady = true;
}

void Wiring_EncoderEnableInterrupt(BoardEventHandler onChange)
{
    ASSERT(encoderReady);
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

bool Wiring_EncoderButtonIsPressed(void)
{
    ASSERT(encoderReady);
    return !Gpio_Read(encoderButtonPin);
}

void Wiring_SignalInit(void)
{
    Rcc_EnableClocks(RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_DMA1EN, RCC_APB1ENR_TIM3EN, 0U);

    Pwm_Init(SIGNAL_TIM, SIGNAL_PWM_HZ);
    Pwm_EnableChannel(SIGNAL_TIM, SIGNAL_TIM_CH);
    Gpio_Configure(signalPin, GPIO_ALTERNATE, GPIO_PULL_NONE,
                   GPIO_PUSH_PULL, GPIO_SPEED_LOW, GPIO_AF2_TIM3_4_5);

    Pwm_Start(SIGNAL_TIM);

    signalReady = true;
}

void Wiring_SignalPlay(const uint16_t *pattern, uint16_t size, bool loop)
{
    ASSERT(signalReady);

    DmaConfig dma = signalDma;
    dma.mode = loop ? DMA_MODE_CIRCULAR : DMA_MODE_ONCE;

    volatile void *duty = Pwm_GetDutyAddress(SIGNAL_TIM, SIGNAL_TIM_CH);

    Dma_StartToPeripheral(&dma, duty, pattern, size);
    Pwm_EnableDmaRequest(SIGNAL_TIM);
}

void Wiring_SignalStop(void)
{
    ASSERT(signalReady);

    Dma_Stop(signalDma.stream);
    Pwm_SetDuty(SIGNAL_TIM, SIGNAL_TIM_CH, 0U);
}

void Wiring_StopwatchInit(void)
{
    Rcc_EnableClocks(0U, RCC_APB1ENR_TIM5EN, 0U);
    Rcc_ResetApb1(RCC_APB1RSTR_TIM5RST);

    Counter_Init(STOPWATCH_TIM, STOPWATCH_TICK_HZ);

    stopwatchReady = true;
}

void Wiring_StopwatchStart(void)
{
    ASSERT(stopwatchReady);
    Counter_Start(STOPWATCH_TIM);
}

void Wiring_StopwatchStop(void)
{
    ASSERT(stopwatchReady);
    Counter_Stop(STOPWATCH_TIM);
}

void Wiring_StopwatchReset(void)
{
    ASSERT(stopwatchReady);
    Counter_Reset(STOPWATCH_TIM);
}

uint32_t Wiring_StopwatchReadMs(void)
{
    ASSERT(stopwatchReady);
    return Counter_Read(STOPWATCH_TIM) / STOPWATCH_TICKS_PER_MS;
}

// Reset or flashing can stop the CPU in the middle of a read. The device does not
// know about it: it keeps SDA low and waits for the next clock, so the bus looks
// busy until power-off. Clock pulses let it finish the byte and release SDA.
static void Wiring_ReleaseBus(void)
{
    Gpio_Configure(sdaPin, GPIO_INPUT, GPIO_PULL_NONE,
                   GPIO_OPEN_DRAIN, GPIO_SPEED_LOW, 0U);

    sclPin.port->BSRR = BIT(sclPin.pin);               // high before it is an output
    Gpio_Configure(sclPin, GPIO_OUTPUT, GPIO_PULL_NONE,
                   GPIO_OPEN_DRAIN, GPIO_SPEED_LOW, 0U);

    for (uint32_t i = 0U; i < BUS_RELEASE_CLOCKS && !Gpio_Read(sdaPin); i++) {
        sclPin.port->BSRR = BIT(sclPin.pin + 16U);    // low
        Wiring_WaitMs(1U);
        sclPin.port->BSRR = BIT(sclPin.pin);          // high
        Wiring_WaitMs(1U);
    }
}

// At least ms
static void Wiring_WaitMs(uint32_t ms)
{
    uint32_t startMs = Tick_GetMs();

    while (Tick_GetMs() - startMs <= ms) {
    }
}
