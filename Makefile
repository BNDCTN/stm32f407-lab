# Firmware build for VS Code (or any terminal), using the toolchain bundled
# with STM32CubeIDE. CubeIDE keeps its own managed build in Debug/ - the two
# builds are independent.
#
#   make           build build/GPT_GPIO.elf
#   make lcd_diag  build build/lcd_diag.elf (display test, Tools/lcd_diag)
#   make clean     remove build/
#
# New .c files in the folders below are picked up automatically.
# A new source FOLDER must be added to SRC_DIRS and INCLUDE_DIRS here,
# and also to the CubeIDE project settings and .vscode/settings.json.

TARGET    := GPT_GPIO
BUILD_DIR := build

# Directory with arm-none-eabi-* tools; empty means "take them from PATH".
# VS Code tasks pass it from .vscode/settings.json.
TOOLCHAIN_BIN ?=
PREFIX := $(if $(TOOLCHAIN_BIN),$(TOOLCHAIN_BIN)/,)arm-none-eabi-
CC     := $(PREFIX)gcc
SIZE   := $(PREFIX)size

SRC_DIRS := \
    Application \
    Components \
    BoardSupport \
    Peripherals \
    Core/Src \
    Drivers/STM32F4xx_HAL_Driver/Src

INCLUDE_DIRS := \
    Application \
    Components \
    BoardSupport \
    Peripherals \
    Core/Inc \
    Drivers/STM32F4xx_HAL_Driver/Inc \
    Drivers/STM32F4xx_HAL_Driver/Inc/Legacy \
    Drivers/CMSIS/Device/ST/STM32F4xx/Include \
    Drivers/CMSIS/Include

DEFINES := DEBUG USE_HAL_DRIVER STM32F407xx HSE_VALUE=8000000

C_SOURCES   := $(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.c))
ASM_SOURCES := Core/Startup/startup_stm32f407vgtx.s
LINKER_FILE := STM32F407VGTX_FLASH.ld

# Same flags as the CubeIDE Debug configuration
CPU     := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
CFLAGS  := $(CPU) -std=gnu11 -g3 -O0 -Wall -Wextra \
           -ffunction-sections -fdata-sections --specs=nano.specs \
           $(addprefix -D,$(DEFINES)) $(addprefix -I,$(INCLUDE_DIRS)) \
           -MMD -MP
ASFLAGS := $(CPU) -g3 -x assembler-with-cpp -MMD -MP
LDFLAGS := $(CPU) -T$(LINKER_FILE) --specs=nosys.specs --specs=nano.specs \
           -Wl,-Map=$(BUILD_DIR)/$(TARGET).map -Wl,--gc-sections -static \
           -Wl,--start-group -lc -lm -Wl,--end-group

# Object files mirror the source tree, so equal file names never clash
OBJECTS := $(addprefix $(BUILD_DIR)/,$(C_SOURCES:.c=.o) $(ASM_SOURCES:.s=.o))

# Stand-alone tools: own main(), only the drivers they need, no application
LCD_DIAG_SOURCES := Tools/lcd_diag/lcd_diag.c Peripherals/gpio.c Peripherals/tick.c \
                    $(wildcard Core/Src/*.c)
LCD_DIAG_OBJECTS := $(addprefix $(BUILD_DIR)/,$(LCD_DIAG_SOURCES:.c=.o) $(ASM_SOURCES:.s=.o))

# Bit-banged SPI: -O2 makes a full-screen fill several times faster than -O0
$(BUILD_DIR)/Tools/lcd_diag/lcd_diag.o: CFLAGS += -O2

.PHONY: all clean lcd_diag

all: $(BUILD_DIR)/$(TARGET).elf

lcd_diag: $(BUILD_DIR)/lcd_diag.elf

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) $(LINKER_FILE)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD_DIR)/lcd_diag.elf: $(LCD_DIAG_OBJECTS) $(LINKER_FILE)
	$(CC) $(LCD_DIAG_OBJECTS) $(subst $(TARGET).map,lcd_diag.map,$(LDFLAGS)) -o $@
	$(SIZE) $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)

# Header dependencies: a changed .h rebuilds the .c files that include it
-include $(OBJECTS:.o=.d) $(LCD_DIAG_OBJECTS:.o=.d)
