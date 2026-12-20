.SUFFIXES:
.DEFAULT_GOAL := all

TARGET := nxbiketracker
BUILD := build
APP_TITLE := Zone 2 Bike Timer
APP_AUTHOR := nxbiketracker
APP_VERSION := 1.0.0
PYTHON ?= python3

.PHONY: test test-sanitize clean
test:
	$(PYTHON) -B -m unittest discover -s tests -v
test-sanitize:
	NXBIKETRACKER_SANITIZE=1 $(PYTHON) -B -m unittest discover -s tests -v
clean:
	rm -rf $(BUILD) dist $(TARGET).nro $(TARGET).elf $(TARGET).nacp $(TARGET).map

# Host tests and cleanup do not require the Switch SDK.
ifneq ($(filter-out test test-sanitize clean,$(or $(MAKECMDGOALS),all)),)
DEVKITPRO ?= /opt/devkitpro
TOPDIR ?= $(CURDIR)
include $(DEVKITPRO)/libnx/switch_rules

ARCH := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CFLAGS := -g -O2 -Wall -Wextra -Werror -std=gnu11 -ffunction-sections $(ARCH) $(INCLUDE) -D__SWITCH__ -DNXBIKETRACKER_VERSION=\"$(APP_VERSION)\"
LDFLAGS = -specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)
LIBS := -lnx

ifneq ($(BUILD),$(notdir $(CURDIR)))
export OUTPUT := $(CURDIR)/$(TARGET)
export TOPDIR := $(CURDIR)
export VPATH := $(CURDIR)/source
export DEPSDIR := $(CURDIR)/$(BUILD)
export OFILES := $(notdir $(patsubst %.c,%.o,$(wildcard source/*.c)))
export INCLUDE := -I$(CURDIR)/include -I$(LIBNX)/include
export LIBPATHS := -L$(LIBNX)/lib
CUSTOM_ICON := $(wildcard $(CURDIR)/assets/icon.jpg)
APP_ICON := $(if $(CUSTOM_ICON),$(CUSTOM_ICON),$(CURDIR)/$(BUILD)/icon.jpg)
export APP_ICON
export LD := $(CC)
export NROFLAGS := --icon=$(APP_ICON) --nacp=$(CURDIR)/$(TARGET).nacp
.PHONY: all $(BUILD) package
all: $(BUILD)
$(BUILD):
	@mkdir -p $@
	@if [ ! -f "$(APP_ICON)" ]; then $(PYTHON) -B tools/gen_icon.py "$(APP_ICON)"; fi
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile
package: all
	$(PYTHON) -B tools/package.py $(APP_VERSION)
else
all: $(OUTPUT).nro
$(OUTPUT).nro: $(OUTPUT).elf $(OUTPUT).nacp $(APP_ICON)
$(OUTPUT).elf: $(OFILES)
-include $(OFILES:.o=.d)
endif
endif
