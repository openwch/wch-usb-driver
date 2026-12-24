########################################
# Build Makefile for Examples
########################################

# --- Check for CHIP Parameter ---
ifneq ($(filter all flash, $(MAKECMDGOALS)),)
  ifndef CHIP
    $(error No 'CHIP' parameter provided, Usage: make all -j8 CHIP=ch32v205rct6)
  endif

  ifeq ($(filter $(CHIP), $(SUPPORTED_CHIPS)),)
    $(error This example does not support the chip '$(CHIP)')
  endif

# --- Output Directories ---
OBJECT_DIR := build/$(CHIP)/object
OUTPUT_DIR := build/$(CHIP)/output

# --- Create Output Directories ---
$(shell mkdir -p $(OBJECT_DIR))
$(shell mkdir -p $(OUTPUT_DIR))

# --- Target and Output Files ---
TARGET := $(notdir $(CURDIR))
ELF_FILE := $(OUTPUT_DIR)/$(TARGET).elf
BIN_FILE := $(OUTPUT_DIR)/$(TARGET).bin
HEX_FILE := $(OUTPUT_DIR)/$(TARGET).hex
MAP_FILE := $(OUTPUT_DIR)/$(TARGET).map
LST_FILE := $(OUTPUT_DIR)/$(TARGET).lst

# --- Root Directory ---
ROOT_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../)

# --- Include Directories ---
INCLUDES := \
	$(ROOT_DIR)/include \
	src

# --- Chip Makefile ---
CHIP_MK := $(wildcard $(ROOT_DIR)/chips/*/$(CHIP).mk)

# --- Family Directories ---
FAMILY_DIR := $(abspath $(CHIP_MK)/../)

# --- Include Chip and Family Makefiles ---
include $(CHIP_MK)
include $(FAMILY_DIR)/family.mk

# --- Add C Source Files Directories ---
SRC_DIR += \
	$(abspath src) \
	$(ROOT_DIR)/src \
	$(wildcard $(ROOT_DIR)/src/class/*) \
	$(wildcard $(ROOT_DIR)/src/vendor/*/*)

# --- Add C Source Files ---
SRCS += $(foreach dir,$(SRC_DIR),$(wildcard $(dir)/*.c))

# --- Compiler Flags ---
CFLAGS += \
	-Os \
	-fmessage-length=0 \
	-fsigned-char \
	-ffunction-sections \
	-fdata-sections \
	-fno-common \
	-Wunused \
	-Wuninitialized \
	-g \
	-std=gnu11 \
	$(addprefix -I,$(INCLUDES)) \
	$(addprefix -L,$(LIB_DIR))

# --- Linker Flags ---
LDFLAGS += \
	$(CFLAGS) \
	-nostartfiles \
	-Xlinker \
	--gc-sections \
	-Wl,--print-memory-usage \
	-Wl,-Map,$(MAP_FILE) \
	--specs=nano.specs \
	--specs=nosys.specs

# --- Object Files ---
OBJECT_FILES := \
	$(addprefix $(OBJECT_DIR)/,$(notdir $(ASMS:.S=.o))) \
	$(addprefix $(OBJECT_DIR)/,$(notdir $(SRCS:.c=.o)))

# --- Dependency Files ---
-include $(OBJECT_FILES:.o=.d)

# --- Vpath for Source Files ---
vpath %.S $(ASM_DIR)
vpath %.c $(SRC_DIR)

# --- OpenOCD Paths ---
OPENOCD ?= openocd
OPENOCD_CFG_DIR ?= C:/MounRiver/MounRiver_Studio3/resources/app/resources/win32/components/WCH/OpenOCD/OpenOCD/bin

# --- Select OpenOCD Config by Architecture ---
ifneq ($(findstring arm-,$(PREFIX)),)
OPENOCD_CFG := wch-arm.cfg
else
OPENOCD_CFG := wch-riscv.cfg
endif

endif

# --- Build Targets ---
all: $(BIN_FILE) $(HEX_FILE) $(LST_FILE)

# --- Clear Target ---
clear:
	@rm -rf build
	@echo "Clear complete!"

# --- Flash Target ---
flash: $(HEX_FILE)
	@echo "[FLASH] $(HEX_FILE) -> $(CHIP)"
	@$(OPENOCD) -s "$(OPENOCD_CFG_DIR)" -f "$(OPENOCD_CFG)" -c "program $(HEX_FILE) verify reset exit"

# --- Build All Supported Chips ---
all_chips:
	@for chip in $(SUPPORTED_CHIPS); do \
		$(MAKE) --no-print-directory all CHIP=$$chip; \
	done

# --- Compilation Rules ---
$(BIN_FILE): $(ELF_FILE)
	@$(OBJCOPY) -Obinary $< $(BIN_FILE)

$(HEX_FILE): $(ELF_FILE)
	@$(OBJCOPY) -Oihex $< $(HEX_FILE)

$(LST_FILE): $(ELF_FILE)
	@$(OBJDUMP) --all-headers --demangle --disassemble $< > $(LST_FILE)

$(ELF_FILE): $(OBJECT_FILES)
	@echo "[LINK] $@"
	@$(CC) $(LDFLAGS) $(OBJECT_FILES) -o $@
	@echo "Build complete!"

$(OBJECT_DIR)/%.o: %.c
	@echo "[CC]   $< -> $@"
	@$(CC) $(CFLAGS) -MMD -MP -MF"$(@:%.o=%.d)" -c $< -o $@

$(OBJECT_DIR)/%.o: %.S
	@echo "[CC]   $< -> $@"
	@$(CC) $(CFLAGS) -MMD -MP -MF"$(@:%.o=%.d)" -c $< -o $@

# --- Phony Targets ---
.PHONY: all clear flash all_chips
