########################################
# Makefile for CH32F203RBT6 Chip
########################################

# --- Assembly Source Files ---
ASMS += $(FAMILY_DIR)/sdk/Startup/startup_ch32f20x_D8.S

# --- Compiler Flags ---
CFLAGS += -DCH32F20x_D8 -DUSB_COUNT=0 -DFLASH_SECTOR_COUNT=192

# --- Linker Flags ---
LDFLAGS += -T "$(FAMILY_DIR)/sdk/Ld/Link_xb.ld"
