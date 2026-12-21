########################################
# Makefile for Dual Host Examples
########################################

# --- Compiler Flags ---
ifneq ($(USBH0_INDEX),)
CFLAGS += -DUSBH0_INDEX=$(USBH0_INDEX)
endif

ifneq ($(USBH1_INDEX),)
CFLAGS += -DUSBH1_INDEX=$(USBH1_INDEX)
endif

# --- Include Build Makefile ---
include ../../build.mk
