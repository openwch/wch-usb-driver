########################################
# Makefile for CH32F203C8U6 Chip
########################################

# --- Assembly Source Files ---
ASMS += $(FAMILY_DIR)/sdk/Startup/startup_ch32f20x_D6.S

# --- Compiler Flags ---
CFLAGS += -DCH32F20x_D6 -DUSB_COUNT=1 -DFLASH_SECTOR_COUNT=64

# --- Linker Flags ---
LDFLAGS += -T "$(FAMILY_DIR)/sdk/Ld/Link_x8.ld"
