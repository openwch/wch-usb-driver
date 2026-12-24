########################################
# Makefile for CH32V205 Family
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
	$(ROOT_DIR)/port/usbhs \
	$(ROOT_DIR)/port/usbfs

# --- Assembly Source Directories ---
ASM_DIR += $(FAMILY_DIR)/sdk/Startup

# --- Assembly Source Files ---
ASMS += $(FAMILY_DIR)/sdk/Startup/startup_ch32v205.S

# --- C Source Directories ---
SRC_DIR += \
	$(FAMILY_DIR)/sdk/Core \
	$(FAMILY_DIR)/sdk/Debug \
	$(FAMILY_DIR)/sdk/Peripheral/src \
	$(FAMILY_DIR)/board \
	$(ROOT_DIR)/port/usbfs \
	$(ROOT_DIR)/port/usbhs

# --- Compiler Flags ---
CFLAGS += \
	-march=rv32imc_zba_zbb_zbc_zbs_xw \
	-mabi=ilp32 \
	-msmall-data-limit=8 \
	-mno-save-restore

# --- Linker Flags ---
LDFLAGS += \
	-T "$(FAMILY_DIR)/sdk/Ld/Link.ld"
