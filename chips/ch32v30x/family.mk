########################################
# Makefile for CH32V30x Family
########################################

# --- Toolchain ---
PREFIX  := riscv32-wch-elf
CC      := $(PREFIX)-gcc
AR      := $(PREFIX)-ar
OBJCOPY := $(PREFIX)-objcopy
OBJDUMP := $(PREFIX)-objdump

# --- Include Directories ---
INCLUDES += \
	$(FAMILY_DIR)/sdk/Core \
	$(FAMILY_DIR)/sdk/Debug \
	$(FAMILY_DIR)/sdk/Peripheral/inc \
	$(FAMILY_DIR)/board \
	$(ROOT_DIR)/port/usbfs

# --- Assembly Source Directories ---
ASM_DIR += $(FAMILY_DIR)/sdk/Startup

# --- C Source Directories ---
SRC_DIR += \
	$(FAMILY_DIR)/sdk/Core \
	$(FAMILY_DIR)/sdk/Debug \
	$(FAMILY_DIR)/sdk/Peripheral/src \
	$(FAMILY_DIR)/board \
	$(ROOT_DIR)/port/usbfs

# --- Compiler Flags ---
CFLAGS += \
	-march=rv32imac_xw \
	-mabi=ilp32 \
	-msmall-data-limit=8 \
	-msave-restore
