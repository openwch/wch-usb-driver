########################################
# Makefile for CH32F207VCT6 Chip
########################################

# --- Assembly Source Files ---
ASMS += $(FAMILY_DIR)/sdk/Startup/startup_ch32f20x_D8C.S

# --- Compiler Flags ---
CFLAGS += -DCH32F20x_D8C -DUSB_COUNT=1 -DFLASH_SECTOR_COUNT=512

# --- Linker Flags ---
LDFLAGS += -T "$(FAMILY_DIR)/sdk/Ld/Link_xc.ld"
