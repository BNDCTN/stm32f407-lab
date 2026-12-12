/*
 * lcd_diag.c
 *
 * Stand-alone diagnostic firmware for an ST7789V/V3 SPI display module
 * (pins GND VCC SCL SDA RES DC CS BLK). Not part of the application:
 * built with "make lcd_diag", flashed with the "Flash LCD diagnostic" task.
 *
 * Wiring (STM32F407G-DISC1):
 *   GND -> GND            VCC -> 3V
 *   SCL -> PB13           SDA -> PB15
 *   RES -> PB11           DC  -> PB14
 *   CS  -> PB12           BLK -> PB1
 *
 * Step 1, no eyes needed - the controller is asked over the same SDA wire:
 *   - RDDID (04h): display ID, ST7789V answers 85 85 52
 *   - RDDPM (0Ah) after init: power mode, expected 9Ch
 *     (booster on, sleep out, normal mode, display on)
 *   Result on the board LEDs and in the "lcdResult" variable (debugger):
 *     GREEN  - ID and power mode as expected: SCL, SDA, CS, DC, RES all work
 *     ORANGE - ID is 000000: the controller did not answer. Either a write
 *              line is broken, or the module cannot be read back (some boards
 *              do not connect SDA output) - then trust step 2
 *     RED    - an answer came, but the power mode is wrong: the controller
 *              did not accept the init commands (check DC and RES)
 *
 * Step 2, look at the screen (repeats forever, BLUE LED blinks per pattern):
 *   red, green, blue, white, black full screen - dead or stuck pixels, a
 *   colour missing everywhere; 8 colour bars; 1-px grid every 16 px - broken
 *   rows/columns; backlight off for 1 s and back on - BLK works.
 *   Not faults, just settings: red shown as blue (RGB/BGR order) or white
 *   shown as black (inversion) - see LCD_COLOR_ORDER_BGR / LCD_INVERT.
 *
 * The whole controller memory (240 x 320) is filled, so every panel size
 * (240x240, 240x280, 170x320, 172x320...) is fully covered whatever its offset.
 * SPI is bit-banged: simple, works on any pins and can also read.
 */

#include <stdbool.h>
#include <stdint.h>
#include "gpio.h"
#include "tick.h"
#include "fault.h"
#include "stm32f407xx.h"

// --- Settings ----------------------------------------------------------------

#define LCD_INVERT           1  // most IPS ST7789 panels need inversion on
#define LCD_COLOR_ORDER_BGR  0  // set to 1 if red and blue are swapped

#define PATTERN_TIME_MS      1500U

// --- Wiring ------------------------------------------------------------------

static const GpioPin pinScl = { GPIOB, 13U };
static const GpioPin pinSda = { GPIOB, 15U };
static const GpioPin pinRes = { GPIOB, 11U };
static const GpioPin pinDc  = { GPIOB, 14U };
static const GpioPin pinCs  = { GPIOB, 12U };
static const GpioPin pinBlk = { GPIOB,  1U };

static const GpioPin ledGreen  = { GPIOD, 12U };
static const GpioPin ledOrange = { GPIOD, 13U };
static const GpioPin ledRed    = { GPIOD, 14U };
static const GpioPin ledBlue   = { GPIOD, 15U };

// --- ST7789 ------------------------------------------------------------------

#define LCD_RAM_WIDTH        240U
#define LCD_RAM_HEIGHT       320U

#define CMD_SWRESET          0x01U
#define CMD_RDDID            0x04U
#define CMD_RDDPM            0x0AU
#define CMD_SLPOUT           0x11U
#define CMD_NORON            0x13U
#define CMD_INVOFF           0x20U
#define CMD_INVON            0x21U
#define CMD_DISPON           0x29U
#define CMD_CASET            0x2AU
#define CMD_RASET            0x2BU
#define CMD_RAMWR            0x2CU
#define CMD_MADCTL           0x36U
#define CMD_COLMOD           0x3AU

#define COLMOD_16BIT         0x55U
#define MADCTL_BGR           0x08U
#define POWER_MODE_EXPECTED  0x9CU

// RGB565
#define COLOR_BLACK          0x0000U
#define COLOR_WHITE          0xFFFFU
#define COLOR_RED            0xF800U
#define COLOR_GREEN          0x07E0U
#define COLOR_BLUE           0x001FU
#define COLOR_YELLOW         0xFFE0U
#define COLOR_CYAN           0x07FFU
#define COLOR_MAGENTA        0xF81FU

typedef enum {
    LCD_VERDICT_OK,
    LCD_VERDICT_NO_ANSWER,
    LCD_VERDICT_BAD_POWER_MODE
} LcdVerdict;

// Which DC level the controller wanted while it was answering
typedef enum {
    LCD_READ_NONE,          // no answer with either level
    LCD_READ_DC_LOW,        // DC stays low (command) during the answer
    LCD_READ_DC_HIGH        // DC goes high (data) for the answer
} LcdReadMode;

// Watch it in the debugger
typedef struct {
    uint32_t    id;         // expected 0x858552
    uint8_t     powerMode;  // expected 0x9C
    LcdReadMode readMode;
    LcdVerdict  verdict;
    uint32_t   cycles;      // completed pattern loops: proves it is running
} LcdResult;

volatile LcdResult lcdResult;

// --- Bit-banged SPI ------------------------------------------------------------
// BSRR: low half sets a pin, high half resets it, in one write, no read-modify-write

#define PIN_HIGH(p)   ((p).port->BSRR = (1UL << (p).pin))
#define PIN_LOW(p)    ((p).port->BSRR = (1UL << ((p).pin + 16U)))
#define PIN_READ(p)   (((p).port->IDR >> (p).pin) & 1UL)

static void Lcd_WriteBits(uint32_t value, uint32_t bits)
{
    // Mode 0: data is set while SCL is low, the controller samples it on the rising edge
    for (uint32_t i = bits; i > 0U; i--) {
        if ((value >> (i - 1U)) & 1UL) {
            PIN_HIGH(pinSda);
        } else {
            PIN_LOW(pinSda);
        }
        PIN_HIGH(pinScl);
        PIN_LOW(pinScl);
    }
}

static void Lcd_Command(uint8_t command)
{
    PIN_LOW(pinDc);
    PIN_LOW(pinCs);
    Lcd_WriteBits(command, 8U);
    PIN_HIGH(pinCs);
}

static void Lcd_Data(const uint8_t *data, uint32_t length)
{
    PIN_HIGH(pinDc);
    PIN_LOW(pinCs);
    for (uint32_t i = 0U; i < length; i++) {
        Lcd_WriteBits(data[i], 8U);
    }
    PIN_HIGH(pinCs);
}

static void Lcd_CommandWithData(uint8_t command, const uint8_t *data, uint32_t length)
{
    Lcd_Command(command);
    Lcd_Data(data, length);
}

// Read commands: the controller drives the same SDA wire, so the MCU pin turns
// into an input after the command. The pull-down makes "no answer" read as 0.
// 24/32-bit reads start with one dummy clock, 8-bit reads do not (datasheet 8.4.2).
// Datasheets and modules disagree on DC during the answer, so it is a parameter.
static uint32_t Lcd_Read(uint8_t command, uint32_t bits, bool dummyClock, bool dcHighForAnswer)
{
    uint32_t value = 0U;

    PIN_LOW(pinDc);
    PIN_LOW(pinCs);
    Lcd_WriteBits(command, 8U);

    Gpio_Configure(pinSda, GPIO_INPUT, GPIO_PULL_DOWN,
                   GPIO_PUSH_PULL, GPIO_SPEED_LOW, 0U);
    if (dcHighForAnswer) {
        PIN_HIGH(pinDc);
    }

    if (dummyClock) {
        PIN_HIGH(pinScl);
        PIN_LOW(pinScl);
    }

    // The controller changes SDA after the falling edge: read while SCL is high
    for (uint32_t i = 0U; i < bits; i++) {
        PIN_HIGH(pinScl);
        value = (value << 1) | PIN_READ(pinSda);
        PIN_LOW(pinScl);
    }

    PIN_HIGH(pinCs);
    Gpio_Configure(pinSda, GPIO_OUTPUT, GPIO_PULL_NONE,
                   GPIO_PUSH_PULL, GPIO_SPEED_MEDIUM, 0U);

    return value;
}

// --- Helpers -------------------------------------------------------------------

static void DelayMs(uint32_t ms)
{
    uint32_t start = Tick_GetMs();
    while ((uint32_t)(Tick_GetMs() - start) < ms) {
    }
}

static void Led_Set(GpioPin led, bool on)
{
    if (on) {
        PIN_HIGH(led);
    } else {
        PIN_LOW(led);
    }
}

static void Lcd_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    const uint8_t columns[4] = { (uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1 };
    const uint8_t rows[4]    = { (uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1 };

    Lcd_CommandWithData(CMD_CASET, columns, 4U);
    Lcd_CommandWithData(CMD_RASET, rows, 4U);
    Lcd_Command(CMD_RAMWR);
}

// Pixel stream after Lcd_SetWindow(): CS stays low for the whole frame
static void Lcd_BeginPixels(void)
{
    PIN_HIGH(pinDc);
    PIN_LOW(pinCs);
}

static void Lcd_EndPixels(void)
{
    PIN_HIGH(pinCs);
}

static void Lcd_FillAll(uint16_t color)
{
    Lcd_SetWindow(0U, 0U, LCD_RAM_WIDTH - 1U, LCD_RAM_HEIGHT - 1U);
    Lcd_BeginPixels();
    for (uint32_t i = 0U; i < LCD_RAM_WIDTH * LCD_RAM_HEIGHT; i++) {
        Lcd_WriteBits(color, 16U);
    }
    Lcd_EndPixels();
}

static void Lcd_ColorBars(void)
{
    static const uint16_t bars[8] = {
        COLOR_WHITE, COLOR_YELLOW, COLOR_CYAN, COLOR_GREEN,
        COLOR_MAGENTA, COLOR_RED, COLOR_BLUE, COLOR_BLACK
    };
    const uint32_t barWidth = LCD_RAM_WIDTH / 8U;

    Lcd_SetWindow(0U, 0U, LCD_RAM_WIDTH - 1U, LCD_RAM_HEIGHT - 1U);
    Lcd_BeginPixels();
    for (uint32_t y = 0U; y < LCD_RAM_HEIGHT; y++) {
        for (uint32_t x = 0U; x < LCD_RAM_WIDTH; x++) {
            Lcd_WriteBits(bars[x / barWidth], 16U);
        }
    }
    Lcd_EndPixels();
}

// White 1-px lines every 16 px on black: a dead row or column shows as a gap
static void Lcd_Grid(void)
{
    Lcd_SetWindow(0U, 0U, LCD_RAM_WIDTH - 1U, LCD_RAM_HEIGHT - 1U);
    Lcd_BeginPixels();
    for (uint32_t y = 0U; y < LCD_RAM_HEIGHT; y++) {
        for (uint32_t x = 0U; x < LCD_RAM_WIDTH; x++) {
            bool line = (x % 16U == 0U) || (y % 16U == 0U);
            Lcd_WriteBits(line ? COLOR_WHITE : COLOR_BLACK, 16U);
        }
    }
    Lcd_EndPixels();
}

// --- Setup ---------------------------------------------------------------------

static void Diag_InitPins(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIODEN;
    (void)RCC->AHB1ENR;     // errata: wait until the clock is on

    // Idle levels before the pins become outputs: CS high, SCL low, reset held
    PIN_HIGH(pinCs);
    PIN_LOW(pinScl);
    PIN_LOW(pinRes);
    PIN_LOW(pinBlk);

    // The two bus wires switch fast: with low speed (2 MHz) their edges get round
    Gpio_Configure(pinScl, GPIO_OUTPUT, GPIO_PULL_NONE, GPIO_PUSH_PULL, GPIO_SPEED_MEDIUM, 0U);
    Gpio_Configure(pinSda, GPIO_OUTPUT, GPIO_PULL_NONE, GPIO_PUSH_PULL, GPIO_SPEED_MEDIUM, 0U);

    const GpioPin outputs[] = { pinRes, pinDc, pinCs, pinBlk,
                                ledGreen, ledOrange, ledRed, ledBlue };
    for (uint32_t i = 0U; i < sizeof(outputs) / sizeof(outputs[0]); i++) {
        Gpio_Configure(outputs[i], GPIO_OUTPUT, GPIO_PULL_NONE,
                       GPIO_PUSH_PULL, GPIO_SPEED_LOW, 0U);
    }
}

static void Lcd_HardwareReset(void)
{
    PIN_LOW(pinRes);
    DelayMs(20U);
    PIN_HIGH(pinRes);
    DelayMs(150U);  // the controller loads its defaults after reset
}

static void Lcd_Init(void)
{
    Lcd_Command(CMD_SWRESET);
    DelayMs(150U);

    Lcd_Command(CMD_SLPOUT);
    DelayMs(120U);  // sleep out needs 120 ms before the next sleep command

    const uint8_t colmod = COLMOD_16BIT;
    Lcd_CommandWithData(CMD_COLMOD, &colmod, 1U);

    const uint8_t madctl = LCD_COLOR_ORDER_BGR ? MADCTL_BGR : 0x00U;
    Lcd_CommandWithData(CMD_MADCTL, &madctl, 1U);

    Lcd_Command(LCD_INVERT ? CMD_INVON : CMD_INVOFF);
    Lcd_Command(CMD_NORON);
    Lcd_Command(CMD_DISPON);
    DelayMs(20U);
}

static void Diag_ShowVerdict(void)
{
    Led_Set(ledGreen,  lcdResult.verdict == LCD_VERDICT_OK);
    Led_Set(ledOrange, lcdResult.verdict == LCD_VERDICT_NO_ANSWER);
    Led_Set(ledRed,    lcdResult.verdict == LCD_VERDICT_BAD_POWER_MODE);
}

// --- Main ----------------------------------------------------------------------

int main(void)
{
    Tick_Init();
    Diag_InitPins();

    Lcd_HardwareReset();

    // Step 1: ask the controller, first with DC low, then with DC high
    lcdResult.readMode = LCD_READ_NONE;
    lcdResult.id = Lcd_Read(CMD_RDDID, 24U, true, false);
    if (lcdResult.id != 0U) {
        lcdResult.readMode = LCD_READ_DC_LOW;
    } else {
        lcdResult.id = Lcd_Read(CMD_RDDID, 24U, true, true);
        if (lcdResult.id != 0U) {
            lcdResult.readMode = LCD_READ_DC_HIGH;
        }
    }

    Lcd_Init();
    lcdResult.powerMode = (uint8_t)Lcd_Read(CMD_RDDPM, 8U, false,
                                            lcdResult.readMode == LCD_READ_DC_HIGH);

    if (lcdResult.id == 0U) {
        lcdResult.verdict = LCD_VERDICT_NO_ANSWER;
    } else if (lcdResult.powerMode != POWER_MODE_EXPECTED) {
        lcdResult.verdict = LCD_VERDICT_BAD_POWER_MODE;
    } else {
        lcdResult.verdict = LCD_VERDICT_OK;
    }
    Diag_ShowVerdict();

    // Step 2: patterns, forever
    PIN_HIGH(pinBlk);

    static const uint16_t solidColors[] = {
        COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_WHITE, COLOR_BLACK
    };

    while (1) {
        for (uint32_t i = 0U; i < sizeof(solidColors) / sizeof(solidColors[0]); i++) {
            Led_Set(ledBlue, true);
            Lcd_FillAll(solidColors[i]);
            Led_Set(ledBlue, false);
            DelayMs(PATTERN_TIME_MS);
        }

        Led_Set(ledBlue, true);
        Lcd_ColorBars();
        Led_Set(ledBlue, false);
        DelayMs(PATTERN_TIME_MS);

        Led_Set(ledBlue, true);
        Lcd_Grid();
        Led_Set(ledBlue, false);
        DelayMs(PATTERN_TIME_MS);

        // Backlight check: the grid must vanish for a second
        PIN_LOW(pinBlk);
        DelayMs(1000U);
        PIN_HIGH(pinBlk);
        DelayMs(500U);

        lcdResult.cycles++;
    }
}
