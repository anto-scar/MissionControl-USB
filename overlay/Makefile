# Builds controller-manager.ovl. Requires devkitA64, libnx and switch-tools (pacman group: switch-dev).
ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>/devkitpro")
endif

include $(DEVKITPRO)/libnx/switch_rules

# The file name stays the one of v2.0.0, whose updater only accepts that
TARGET      := controller-manager
APP_TITLE   := JoyNexus
APP_AUTHOR  := anto-scar
APP_VERSION := $(shell cat ../VERSION)
BUILD       := build
CORE        := ../app/source/core

ARCH     := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CXXFLAGS := -std=gnu++20 -g -Wall -Wextra -Wno-missing-field-initializers -O2 -ffunction-sections -fdata-sections \
            -fno-exceptions $(ARCH) -D__SWITCH__ -DAPP_VERSION='"$(APP_VERSION)"' -isystem $(LIBNX)/include -isystem third_party/libtesla
LDFLAGS  := -specs=$(LIBNX)/switch.specs -g $(ARCH) -Wl,--gc-sections
OBJECTS  := $(BUILD)/main.o $(BUILD)/files.o $(BUILD)/ini.o $(BUILD)/strings.o

.PHONY: all clean

all: $(TARGET).ovl

$(TARGET).ovl: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).nacp
	elf2nro $< $@ --nacp=$(BUILD)/$(TARGET).nacp

$(BUILD)/$(TARGET).nacp: Makefile ../VERSION | $(BUILD)
	nacptool --create "$(APP_TITLE)" "$(APP_AUTHOR)" "$(APP_VERSION)" $@

$(BUILD)/$(TARGET).elf: $(OBJECTS)
	$(CXX) $(LDFLAGS) $^ -L$(LIBNX)/lib -lnx -o $@

$(BUILD)/main.o: source/main.cpp Makefile ../VERSION | $(BUILD)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/%.o: $(CORE)/%.cpp Makefile ../VERSION | $(BUILD)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD) $(TARGET).ovl

-include $(OBJECTS:.o=.d)
