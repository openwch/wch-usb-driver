########################################
# Makefile for CH32F208RBT6 Chip
########################################

# --- Assembly Source Files ---
ASMS += $(FAMILY_DIR)/sdk/Startup/startup_ch32f20x_D8W.S

# --- Compiler Flags ---
CFLAGS += -DCH32F20x_D8W -DUSB_COUNT=1 -DFLASH_SECTOR_COUNT=192

# --- Linker Flags ---
LDFLAGS += -T "$(FAMILY_DIR)/sdk/Ld/Link_xb.ld"
