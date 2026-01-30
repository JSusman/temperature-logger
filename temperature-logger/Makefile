######################################
# STM32F411RE Temperature Logger Makefile
# 
# This Makefile automates:
# 1. Compiling C source files (.c) into object files (.o)
# 2. Assembling startup code (.s) into object file
# 3. Linking all object files into an ELF executable
# 4. Converting ELF to .bin/.hex for flashing
# 5. Flashing to target via ST-Link
######################################

######################################
# Target Configuration
######################################
# Target binary name (output will be build/temperature-logger.elf)
TARGET = temperature-logger

# Build directory - all intermediate and output files go here
BUILD_DIR = build

######################################
# Toolchain - Cross-compiler for ARM Cortex-M4
######################################
# Prefix for all ARM GCC tools
PREFIX = arm-none-eabi-

# Define each tool explicitly
CC = $(PREFIX)gcc           # C compiler
AS = $(PREFIX)gcc -x assembler-with-cpp  # Assembler
CP = $(PREFIX)objcopy       # Binary converter (ELF to BIN/HEX)
SZ = $(PREFIX)size          # Size calculator
AR = $(PREFIX)ar            # Archive tool (for libraries)
GDB = $(PREFIX)gdb          # Debugger

# Hex/Bin converter format
HEX = $(CP) -O ihex         # Intel HEX format
BIN = $(CP) -O binary -S    # Raw binary format

######################################
# Source Files
######################################
# C source files - add your .c files here as you create them
C_SOURCES =  \
src/main.c \
src/uart.c \
src/i2c.c \
src/mcp9808.c \
src/ram_eeprom.c \
src/data_logger.c \
CMSIS/Source/system_stm32f4xx.c

# Assembly source files - startup code
ASM_SOURCES =  \
startup/startup_stm32f411xe.s

######################################
# Include Paths
######################################
# -I flag tells compiler where to find .h files
C_INCLUDES =  \
-Iinc \
-ICMSIS/Include

######################################
# Compiler Flags
######################################
# CPU architecture flags
# -mcpu: Cortex-M4 processor
# -mthumb: Use Thumb instruction set (16/32-bit instructions, more code-dense)
# -mfpu: Hardware floating-point unit
# -mfloat-abi: How to handle floating point (hard = use FPU)
CPU = -mcpu=cortex-m4
FPU = -mfpu=fpv4-sp-d16
FLOAT-ABI = -mfloat-abi=hard
MCU = $(CPU) -mthumb $(FPU) $(FLOAT-ABI)

# Preprocessor definitions
# -D defines macros for the preprocessor
# STM32F411xE: Tells CMSIS which exact chip we're using
# USE_FULL_ASSERT: Enable assertion checks (optional, good for debugging)
C_DEFS =  \
-DSTM32F411xE

# Compiler optimization and debugging flags
# -O0: No optimization (easier debugging, larger/slower code)
# -g3: Maximum debug information
# -fdata-sections: Each data item in its own section (allows --gc-sections)
# -ffunction-sections: Each function in its own section (allows --gc-sections)
# -Wall: Enable all common warnings
# -fstack-usage: Generate stack usage info
OPT = -O0

# Complete C compiler flags
CFLAGS = $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT)
CFLAGS += -g3 -gdwarf-2
CFLAGS += -fdata-sections -ffunction-sections
CFLAGS += -Wall -Wextra
CFLAGS += -fstack-usage
CFLAGS += --specs=nano.specs  # Use newlib-nano (smaller C library for embedded)

# Assembler flags (similar to C flags)
ASFLAGS = $(MCU) $(OPT)
ASFLAGS += -g3 -gdwarf-2
ASFLAGS += -Wall -Wextra
ASFLAGS += --specs=nano.specs

######################################
# Linker Flags
######################################
# -T: Linker script path
# -Wl,--gc-sections: Remove unused sections (reduces code size)
# -Wl,-Map: Generate map file (shows memory usage)
# --specs=nosys.specs: Minimal system calls (embedded, no OS)
LDSCRIPT = linker/STM32F411RETx_FLASH.ld

LIBS = -lc -lm -lnosys  # Link standard C library, math library, no-system library
LIBDIR =                 # Library search paths (none needed for now)

LDFLAGS = $(MCU)
LDFLAGS += --specs=nano.specs --specs=nosys.specs
LDFLAGS += -T$(LDSCRIPT)
LDFLAGS += $(LIBDIR) $(LIBS)
LDFLAGS += -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref  # Generate map file
LDFLAGS += -Wl,--gc-sections  # Garbage collect unused sections
LDFLAGS += -Wl,--print-memory-usage  # Show memory usage after linking
LDFLAGS += -u _printf_float 

######################################
# Build Process
######################################
# Default target - builds everything
all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

# Generate list of object files from source files
# Converts src/main.c -> build/src/main.o
OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))

# Converts startup/startup_stm32f411xe.s -> build/startup_stm32f411xe.o
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

# Compile C source files into object files
# $< = source file (e.g., src/main.c)
# $@ = target file (e.g., build/main.o)
$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR) 
	@echo "Compiling: $<"
	$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

# Assemble startup file into object file
$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	@echo "Assembling: $<"
	$(AS) -c $(ASFLAGS) $< -o $@

# Link all object files into ELF executable
# ELF = Executable and Linkable Format (contains debug info, symbols)
$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	@echo "Linking: $@"
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	@echo ""
	@echo "Memory Usage:"
	$(SZ) $@
	@echo ""

# Convert ELF to Intel HEX format (used by some programmers)
$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	@echo "Creating HEX: $@"
	$(HEX) $< $@
	
# Convert ELF to raw binary (used by ST-Link)
$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	@echo "Creating BIN: $@"
	$(BIN) $< $@	

# Create build directory if it doesn't exist
$(BUILD_DIR):
	mkdir $@

######################################
# Utility Targets
######################################
# Clean build artifacts
clean:
	-rm -fR $(BUILD_DIR)

# Flash binary to STM32 using ST-Link
# Uses ST-Link CLI utility (must be in PATH)
flash: all
	st-flash write $(BUILD_DIR)/$(TARGET).bin 0x8000000

# Erase entire flash
erase:
	st-flash erase

# Display help
help:
	@echo "Available targets:"
	@echo "  all      - Build project (default)"
	@echo "  clean    - Remove build artifacts"
	@echo "  flash    - Build and flash to target"
	@echo "  erase    - Erase flash memory"
	@echo "  size     - Show memory usage"
	@echo "  help     - Show this help"

# Show memory usage without building
size: $(BUILD_DIR)/$(TARGET).elf
	$(SZ) $

######################################
# Phony Targets
######################################
# These targets don't create files with these names
.PHONY: all clean flash erase help size