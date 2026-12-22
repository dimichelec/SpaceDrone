# Project Name
TARGET = spacedrone

USE_DAISYSP_LGPL = 1

# Sources
CPP_SOURCES = spacedrone.cpp

# Prefer sibling checkouts; fall back to dependencies included as submodules.
LIBDAISY_DIR = ../libDaisy
DAISYSP_DIR = ../DaisySP

ifeq ($(wildcard $(LIBDAISY_DIR)/core/Makefile),)
LIBDAISY_DIR = libDaisy
endif

ifeq ($(wildcard $(DAISYSP_DIR)/DaisySP-LGPL/Source),)
DAISYSP_DIR = DaisySP
endif

C_INCLUDES += -I$(DAISYSP_DIR)/DaisySP-LGPL/Source

# Core location, and generic Makefile.
SYSTEM_FILES_DIR = $(LIBDAISY_DIR)/core
include $(SYSTEM_FILES_DIR)/Makefile

CPP_STANDARD = -std=gnu++17

ifeq ($(DEBUG), 1)
	CFLAGS += -DDEBUG_MODE
	LDFLAGS += -u _printf_float
endif

