########################################
# Makefile for CH32F20x Family
########################################

# --- Toolchain ---
PREFIX  := arm-none-eabi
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
	-mcpu=cortex-m3 \
	-mthumb \
	-mthumb-interwork
