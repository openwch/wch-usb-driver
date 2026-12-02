########################################
# Makefile for CH32V307WCU6 Chip
########################################

# --- Assembly Source Files ---
ASMS += $(FAMILY_DIR)/sdk/Startup/startup_ch32v30x_D8C.S

# --- Compiler Flags ---
CFLAGS += -DCH32V30x_D8C -DUSB_COUNT=1 -DFLASH_SECTOR_COUNT=56

# --- Linker Flags ---
LDFLAGS += -T "$(FAMILY_DIR)/sdk/Ld/Link_xc.ld"
