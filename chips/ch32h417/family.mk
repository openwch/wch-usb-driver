########################################
# Makefile for CH32H417 Family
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
ASMS += $(FAMILY_DIR)/sdk/Startup/startup_ch32h417_v3f.S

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
	-march=rv32imac_zba_zbb_zbc_zbs_xw \
	-mabi=ilp32 \
	-msmall-data-limit=8 \
	-msave-restore \
	-Os \
	-fmessage-length=0 \
	-fsigned-char \
	-ffunction-sections \
	-fdata-sections \
	-fno-common \
	-Wunused \
	-Wuninitialized \
	-g \
	-gdwarf-4 \
	-std=gnu11 \
	$(addprefix -I,$(INCLUDES)) \
	$(addprefix -L,$(LIB_DIR)) \
	-DCore_V3F

# --- Linker Flags ---
LDFLAGS += \
	$(CFLAGS) \
	-nostartfiles \
	-Xlinker \
	--gc-sections \
	-Wl,--print-memory-usage \
	-Wl,-Map,$(MAP_FILE) \
	--specs=nano.specs \
	--specs=nosys.specs \
	-T "$(FAMILY_DIR)/sdk/Ld/V3F/Link_v3f.ld"
