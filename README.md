# stm32f407-lab

Learning project for the **STM32F407G-DISC1** board. The drivers are written from scratch on top of the registers (CMSIS only, no HAL calls) to understand how the peripherals work.

The repository holds several independent firmwares that share the same drivers.

## Applications

| Application | What it does | Connected by hand |
|---|---|---|
| **Clock** | Shows the date, time and weekday on an OLED display. The time comes from an RTC module with a battery, so it survives a power-off. Measures the temperature and pressure once a minute and draws a graph of the last 24 hours. Has an alarm that blinks an LED , a countdown timer and a stopwatch. A rotary encoder switches the pages, its button opens the settings of a page. The settings and the weather history are kept in an EEPROM. | SSD1306 128x64 (I2C), DS3231 module with an AT24C32 EEPROM, BMP280, rotary encoder, LED |
| **Sandbox** | Button B1 switches the breathing animation of the on-board LEDs, a rotary encoder dims an external LED. | LED, rotary encoder |
| **MediaViewer** | In progress. The goal is a file browser and image viewer for a microSD card on an ST7789 display, later with simple video. For now it shows one image: the green LED means the frame was sent, the red one that sending failed, the orange one that the CPU runs at 16 MHz instead of 168. | ST7789 display |
| **lcd_diag** | Stand-alone test of an ST7789 SPI display. Wiring and the meaning of the LEDs: [lcd_diag.c](Tools/lcd_diag/lcd_diag.c). | ST7789 display |

### Clock: wiring

| Module pin | Board |
|---|---|
| VCC (all modules) | 3V |
| GND (all modules) | GND |
| SCL (all modules) | PB8 |
| SDA (all modules) | PB7 |
| SQW (DS3231) | PE9 |
| Encoder A (CLK) | PE7 |
| Encoder B (DT) | PE8 |
| Encoder button (SW) | PE10 |
| LED (through a resistor to GND) | PA7 |

The modules share one I2C bus and need pull-up resistors on SCL and SDA. Most modules already have them.

**Setting the time:** hold the encoder button on the clock page. Turn to change the selected field, press to go to the next one. After the year, choose SAVE or CANCEL. Holding the button goes back without saving.

**Weather history:** the third page draws the last 24 hours, a short press switches between the pressure and the temperature. The history is also saved in the EEPROM, so it comes back after a power-off. The time without power stays a gap in the graph. The arrow after the pressure shows how it changed in the last 3 hours.

**Alarm:** the fourth page shows the alarm time, a short press turns it on or off, holding the button sets the time (saving it also turns the alarm on). When the alarm rings, the screen blinks over any page. The LED rings for 30 seconds, then pauses for a minute, 3 times, and the alarm stops by itself. Pressing the button stops it earlier.

**Timer:** the fifth page counts down from a set duration, up to 99:59. Holding the button sets the minutes and seconds, a short press starts the timer after a 3-2-1 countdown of beeps, pauses it and goes on. Holding the button while it runs resets it. The LED beeps on the last 5 seconds and at zero, then the timer page opens over any page and blinks until the button is pressed.

**Stopwatch:** the sixth page measures time to a tenth of a second, after an hour it shows hours, minutes and seconds. A short press starts, pauses and goes on, holding the button resets it. TIM5 counts the time, so it does not depend on how often the screen is drawn.

**Status icons:** on every page the top left corner shows an hourglass while the timer runs and a stopwatch while the stopwatch runs, the top right corner shows a bell while the alarm is on.

If the DS3231 reports that its time was lost (on the first start, or after it was left without both power and battery), the firmware writes `initialTime` from [time_service.c](Applications/Clock/services/time_service.c).

**If something is wrong:**

- The red LED is on: the display, the clock, the sensor or the EEPROM did not answer. Check the wires, the power and the I2C addresses (0x3C, 0x68, 0x76 and 0x57).
- The time is shown but does not change: check the SQW wire.

### Sandbox: wiring

| Part | Board |
|---|---|
| LED, through a resistor | PA1 |
| Encoder A | PE7 |
| Encoder B | PE8 |
| Encoder common pin | GND |

### MediaViewer: wiring

The same as for `lcd_diag`.

| Display pin | Board |
|---|---|
| VCC | 3V |
| GND | GND |
| SCL | PB13 |
| SDA | PB15 |
| CS | PB12 |
| DC | PB14 |
| RES | PB11 |
| BLK | PB1 |

**Images:** [Tools/image_to_rgb565.py](Tools/README.md) converts PNG, JPEG and BMP files for the display. The images are not in the repository: before the first build, make `Applications/MediaViewer/images/back4blood.h` from any picture.

## Build and flash

You need Windows, [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html) (its compiler, `make` and programmer are used) and VS Code with the C/C++ and Cortex-Debug extensions.

1. Open the folder in VS Code and install the recommended extensions.
2. In [.vscode/settings.json](.vscode/settings.json), correct the `stm32.*` paths and `C_Cpp.default.compilerPath` for your version of CubeIDE.
3. In the same file, select the application: `"stm32.app": "Clock"`, `"Sandbox"` or `"MediaViewer"`.
4. Connect the board with the USB cable to the ST-LINK connector.

| Action | How |
|---|---|
| Build, write to the board and restart it | `Ctrl+Shift+B` |
| Debug | `F5` |
| Build only, clean, flash `lcd_diag` | Terminal → Run Task... |

Stop the debug session (`Shift+F5`) before flashing: it holds the ST-LINK.

From a terminal, with `make` and `arm-none-eabi-gcc` in `PATH`:

```
make APP=Clock
make APP=Sandbox
make APP=MediaViewer
make lcd_diag
```

The result is in `build/`.

## Structure

```
Applications/   firmwares: main.c, wiring.c (what is connected by hand), controllers;
                larger ones split into services/, pages/ and views/
Components/     button, encoder, press detector, canvas, font, calendar, LED effects, CRC-16, SSD1306, ST7789, DS3231, BMP280, AT24C32: know nothing about the board
BoardSupport/   what is soldered on the board: LEDs, button
Peripherals/    register-level drivers: GPIO, RCC, EXTI, timers, PWM, DMA, I2C, SPI
Core/           startup code, system files, fault handling
Drivers/        CMSIS and HAL from ST, not edited
Tools/          stand-alone diagnostic firmware, image converter
Learning/       old notes, not part of the build
```

The layers, the dependency rules and how to add an application or a driver are described in [ARCHITECTURE.md](ARCHITECTURE.md).
