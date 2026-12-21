# Project architecture

## Layers

```
Applications/   Sandbox, Clock               separate programs: main.c, wiring.c, controllers
    │
    ▼
Components/     button, ssd1306, ds3231...   reusable building blocks, know nothing about the board
    │
BoardSupport/   board                        what is soldered on the STM32F407G-DISC1
    │
    ▼
Peripherals/    gpio, pwm, i2c, rcc...       work with the STM32 peripheral registers
    │
    ▼
Core/           startup, system, fault       platform: startup, clocks, faults
Drivers/        CMSIS, HAL                   ST code, not edited
```

**Dependency rule:** a module includes only headers of the layers below it.

- `Applications/X` → `Components`, `BoardSupport`, `tick.h` (but never another application)
- `Applications/X/wiring.c` → also `Peripherals`: the only application file that sees pins and registers
- `Components` → nothing except `fault.h` and other hardware-free components, as canvas → font5x7 (not even the board)
- `BoardSupport` → `Peripherals`
- `Peripherals` → CMSIS (`stm32f407xx.h`)
- `fault.h` (`ASSERT`) may be included from any layer

`stm32f407xx.h` appears only in `Peripherals/`, `BoardSupport/`, `Core/` and the `wiring.c` of an application.

**How a lower layer reports an event (interrupt) to the upper one:** through a **callback**.
The upper layer passes down a pointer to its function, and the lower layer calls it without
knowing whose it is. This is how `exti.c` calls application code without including its headers:

```
main.c:   Board_ButtonEnableEdgeInterrupt(OnButtonEdge);
board.c:  Exti_Configure(buttonPin, EXTI_EDGE_BOTH, prio, onEdge);
exti.c:   EXTI0_IRQHandler → clear PR → callbacks[0]()  →  OnButtonEdge()
```

**How a component reaches the hardware:** the same way, through a function it was given. `ssd1306.c` prepares the bytes for the display but does not know that they travel over I2C:

```
main.c:     Ssd1306_Init(&display, Wiring_DisplayWrite);
ssd1306.c:  oled->write(framebuffer, size)
wiring.c:   Wiring_DisplayWrite → I2c_Write(I2C1, 0x3C, ...)    pins, address, speed
i2c.c:      START, address, bytes, STOP                         registers
```

## Applications and the board

One firmware = **one** application from `Applications/` + the shared layers. Applications do not see each other, so each has its own `main()`.

**New application:** create `Applications/Name/main.c` (and `wiring.c` if something is connected to the board) and put the name into `stm32.app` in `.vscode/settings.json`. Build, Flash and F5 will work with it.

There is one `BoardSupport` for everyone because there is one board. What is connected by hand is different in every application:

- **`board.c` knows *how* to switch on what is soldered:** the LEDs and button B1. It changes only if the board changes.
- **`wiring.c` knows *what is connected by hand*:** the display in Clock, the encoder and the LED on PA1 in Sandbox. The connection table is in `wiring.h`. Other applications do not see it, so the pins can be changed freely.
- **`main.c` decides *what* to switch on:** first `Board_Init()` (the mandatory base), then only the `Board_LedInit()`, `Board_ButtonInit()` and `Wiring_XxxInit()` it needs.
- A new hand-connected part goes into `wiring.c`: its pins and its own `Wiring_XxxInit()` (clocks, reset, `Gpio_Configure`, driver).
- Before taking a pin or a timer in `wiring.c`, check that `board.c` does not use it: LEDs - PD12-PD15 and TIM4, button - PA0, periodic event - TIM2. The compiler will not notice a conflict.
- Calling a function before its `Init` stops the program through `ASSERT`. Otherwise a write to a peripheral without a clock would be silently ignored.

## Interrupts

- A handler (`*_IRQHandler`) lives in the module that owns the peripheral (`tick.c`, `exti.c`, `timer.c`).
- Its name must match the vector in the startup file **exactly**, otherwise the interrupt silently goes to `Default_Handler`.
- The flag is cleared at the **start** of the handler. `rc_w1` (`EXTI->PR`) and `rc_w0` (`TIMx->SR`) flags are written with a plain `=`, not with `|=` or `&=`.
- A callback runs in interrupt context, so it must be short. It must not wait: debouncing uses the time of the last edge (`Button_OnEdge`), not a delay.
- **All board events have the same priority** (`BOARD_EVENT_IRQ_PRIORITY`, used by `wiring.c` too). Handlers with equal priority do not preempt each other, so data changed only by them (the state of `LightController`) needs no locking.
- Data shared with `main` (code outside interrupts) must be `volatile`, and multi-step updates must be protected, because an interrupt can come in the middle of them.

## Where to put new code

Ask yourself:

| Question | Yes → |
|---|---|
| Is it a behaviour rule of this particular device? ("a long press switches it off") | `Applications/X/`, in a controller |
| Is it useful in any project and needs no hardware? (debounce, effect, filter) | `Components/` |
| Is it soldered on the board? | `BoardSupport/` |
| Is it connected by hand for this project? | `Applications/X/wiring.c` |
| Does it work with the registers of a microcontroller peripheral? | `Peripherals/` |

## Roles in an application

- **`main.c`** - the composition root: creates component instances, connects inputs to controllers, runs the loop. Makes no decisions itself.
- **Controller** (`*_controller`) - decides what to do in response to an event and commands the components and the board.
- **Service** (`services/*_service`) - owns a device or data and keeps it up to date, in the background. Knows nothing about the screen: pages get the data from it through functions.
- **Page** (`pages/*_page`) - one page of the user interface: draws the data of the services and handles the encoder and the button. Does not read devices itself.
- **View** (`views/*_view`) - drawing and formatting shared by several pages. Gets the data as parameters and does not know the services.
- **Navigator** (`navigator`) - keeps the current page and the pages opened over it, and passes input to the top one.

Files in subfolders include each other with the folder: `#include "services/time_service.h"`. The build adds the application folder to the include path only for the application's own files, so shared code still cannot include them.

### How the parts get their dependencies

Not every layer does it the same way, on purpose:

- **Components** (Ds3231, Bmp280, At24c32, Ssd1306, Canvas) are instances: the caller creates the structure and passes the functions that reach the hardware. They are reused in other projects, so what they talk to must be replaceable.
- **Services** exist once: their state is in `static` variables, and their functions take no instance (`TimeService_Now()`). There is one clock and one sensor in the device.
- **Pages** read the services directly through their public functions, without a context passed in. An `#include` fixes the dependency at compile time; a context would let it be chosen at run time, but there is nothing to choose from yet. Worth changing when a second instance or host-side tests appear.

## Rules for components

1. Knows nothing about the product: no "device modes".
2. Receives data from outside (`Button_OnEdge(&button, nowMs, rawPressed)`) and does not fetch it.
3. Keeps its state in a structure created by the caller, so there can be several instances.
4. Is configured by the parameters of `*_Init()`, not by editing the code.

## Rules for peripheral drivers

- An abstraction must **hide complexity** (PSC calculation, AFR fields), not just give a name to one register.
- The contract (which timers, channels, call order) is described in the `.h`.
- The peripheral clock is enabled by the code that knows the wiring (`board.c` or `wiring.c`, through `Rcc_EnableClocks()`), not by the driver.

## Errors

- `ASSERT(condition)` is for programmer errors (wrong arguments, impossible configuration). Under a debugger it stops the program where the failure happened, and `assertFile` and `assertLine` show the exact place.
- Never put an expression with a side effect into `ASSERT`.
- A hardware failure (the display did not answer, a wire came off) is not a programmer error. Such a function returns `false`, and the application decides what to do next. Never wait for a flag without a timeout.
- Fault handlers (HardFault and others) are in `Core/Src/fault.c`.

## What not to do until it is needed

- One-line wrappers (`Rcc_EnableGpioD()`).
- Function pointers or "classes" where they do not remove a dependency between layers.
- A scheduler or an RTOS for two or three periodic tasks.

A new layer or abstraction appears when the same complexity shows up for the second time,
or when a mistake in it is easy to make and hard to find.

## Build

Two independent builds with the same flags:

- **CubeIDE**: managed build in `Debug/` and `Release/`. Configured for `Sandbox` only.
- **VS Code**: `Makefile`, the result is `build/<application>.elf`. Ctrl+Shift+B builds the application selected by `stm32.app` and writes it to the board (the `Flash` task), the `Build` task only builds, F5 starts debugging (needs the Cortex-Debug extension).

A new `.c` in an existing folder is picked up automatically. A **new shared folder** (not an application) must be added in three places:

1. CubeIDE: Properties → C/C++ General → Paths and Symbols (Includes and Source Location);
2. `Makefile`: `SRC_DIRS` and `INCLUDE_DIRS`;
3. `.vscode/settings.json`: `C_Cpp.default.includePath`.

Paths to the ST tools are collected in `.vscode/settings.json` (`stm32.*`). After a CubeIDE update the version numbers in the folder names change, and this is the only place to fix them.

## CubeMX

`stm32f407-lab.ioc` is kept only for reference (pinout). **Do not run Generate Code**:
CubeMX would create `Core/Src/main.c` (a second `main`) and bring USB back.
