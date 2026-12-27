/*
 * wiring.c - MediaViewer
 */

#include "wiring.h"
#include "dma.h"
#include "fault.h"
#include "gpio.h"
#include "rcc.h"
#include "spi.h"
#include "stm32f407xx.h"

#define GPIO_AF5_SPI1_2     5U
#define DISPLAY_SPI         SPI2
#define DISPLAY_SPI_MODE    SPI_MODE_0
#define DISPLAY_SPI_MAX_HZ  15000000U

// 1 - pixels and parameters go by DMA, 0 - by the CPU. Commands always go by the CPU
#define DISPLAY_USE_DMA         1
#define DISPLAY_DMA_TIMEOUT_MS  100U    // 65535 bytes take 66 ms at 8 MHz

// RM0090, DMA1 request mapping: SPI2_TX
static const DmaConfig displayDma = {
    .stream = DMA1_Stream4,
    .channel = 0U,
    .itemSize = DMA_ITEM_8BIT,
    .mode = DMA_MODE_ONCE,
};

static const GpioPin sckPin       = { GPIOB, 13U };
static const GpioPin mosiPin      = { GPIOB, 15U };
static const GpioPin csPin        = { GPIOB, 12U };     // active low
static const GpioPin dcPin        = { GPIOB, 14U };     // low - command, high - data
static const GpioPin resetPin     = { GPIOB, 11U };     // active low
static const GpioPin backlightPin = { GPIOB, 1U };

static bool displayReady = false;

static bool Wiring_DisplayWrite(const uint8_t *data, uint32_t size);
static bool Wiring_DisplayWriteDma(const uint8_t *data, uint32_t size);
static void Wiring_ConfigureOutput(GpioPin pin, bool high);

void Wiring_DisplayInit(void)
{
    Rcc_EnableClocks(RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_DMA1EN, RCC_APB1ENR_SPI2EN, 0U);
    Rcc_ResetApb1(RCC_APB1RSTR_SPI2RST);

    Wiring_ConfigureOutput(csPin, true);
    Wiring_ConfigureOutput(resetPin, false);
    Wiring_ConfigureOutput(dcPin, false);
    Wiring_ConfigureOutput(backlightPin, false);

    // SPI first: it must already hold SCK at the idle level when it gets the pin
    Spi_Init(DISPLAY_SPI, DISPLAY_SPI_MODE, DISPLAY_SPI_MAX_HZ);
    Gpio_Configure(sckPin, GPIO_ALTERNATE, GPIO_PULL_NONE,
                   GPIO_PUSH_PULL, GPIO_SPEED_MEDIUM, GPIO_AF5_SPI1_2);
    Gpio_Configure(mosiPin, GPIO_ALTERNATE, GPIO_PULL_NONE,
                   GPIO_PUSH_PULL, GPIO_SPEED_MEDIUM, GPIO_AF5_SPI1_2);

    displayReady = true;
}

bool Wiring_DisplayWriteCommand(uint8_t command)
{
    ASSERT(displayReady);

    Gpio_Write(dcPin, false);
    return Wiring_DisplayWrite(&command, 1U);
}

bool Wiring_DisplayWriteData(const uint8_t *data, uint32_t size)
{
    ASSERT(displayReady);

    Gpio_Write(dcPin, true);
    return DISPLAY_USE_DMA ? Wiring_DisplayWriteDma(data, size)
                           : Wiring_DisplayWrite(data, size);
}

void Wiring_DisplaySetReset(bool active)
{
    ASSERT(displayReady);
    Gpio_Write(resetPin, !active);
}

void Wiring_DisplaySetBacklight(bool on)
{
    ASSERT(displayReady);
    Gpio_Write(backlightPin, on);
}

static bool Wiring_DisplayWrite(const uint8_t *data, uint32_t size)
{
    Gpio_Write(csPin, false);
    bool sent = Spi_Write(DISPLAY_SPI, data, size);
    Gpio_Write(csPin, true);

    return sent;
}

static bool Wiring_DisplayWriteDma(const uint8_t *data, uint32_t size)
{
    ASSERT(size <= UINT16_MAX);

    Gpio_Write(csPin, false);
    Spi_StartWriteDma(DISPLAY_SPI, &displayDma, data, (uint16_t)size);
    bool sent = Spi_FinishWriteDma(DISPLAY_SPI, &displayDma, DISPLAY_DMA_TIMEOUT_MS);
    Gpio_Write(csPin, true);

    return sent;
}

// The level is set before the pin becomes an output, so there is no short wrong pulse
static void Wiring_ConfigureOutput(GpioPin pin, bool high)
{
    Gpio_Write(pin, high);
    Gpio_Configure(pin, GPIO_OUTPUT, GPIO_PULL_NONE,
                   GPIO_PUSH_PULL, GPIO_SPEED_LOW, 0U);
}
