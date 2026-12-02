########################################
# Makefile for CH32V208GBU6 Chip
########################################

# --- Assembly Source Files ---
ASMS += $(FAMILY_DIR)/sdk/Startup/startup_ch32v20x_D8W.S

# --- Compiler Flags ---
CFLAGS += -DCH32V20x_D8W -DUSB_COUNT=1 -DFLASH_SECTOR_COUNT=24

# --- Linker Flags ---
LDFLAGS += -T "$(FAMILY_DIR)/sdk/Ld/Link_xb.ld"
