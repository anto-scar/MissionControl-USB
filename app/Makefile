# Builds controller-manager.nro. Requires devkitA64, libnx and switch-tools (pacman group: switch-dev).
ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>/devkitpro")
endif

include $(DEVKITPRO)/libnx/switch_rules

TARGET      := controller-manager
APP_TITLE   := Controller Manager
APP_AUTHOR  := anto-scar
APP_VERSION := 1.0.0
BUILD       := build

ARCH     := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CXXFLAGS := -std=gnu++20 -g -Wall -Wextra -O2 -ffunction-sections -fdata-sections \
            -fno-rtti -fno-exceptions $(ARCH) -D__SWITCH__ -isystem $(LIBNX)/include
LDFLAGS  := -specs=$(LIBNX)/switch.specs -g $(ARCH) -Wl,--gc-sections
OBJECTS  := $(patsubst source/%.cpp,$(BUILD)/%.o,$(wildcard source/*.cpp))

.PHONY: all clean

all: $(TARGET).nro

$(TARGET).nro: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).nacp
	elf2nro $< $@ --icon=$(LIBNX)/default_icon.jpg --nacp=$(BUILD)/$(TARGET).nacp

$(BUILD)/$(TARGET).nacp: Makefile | $(BUILD)
	nacptool --create "$(APP_TITLE)" "$(APP_AUTHOR)" "$(APP_VERSION)" $@

$(BUILD)/$(TARGET).elf: $(OBJECTS)
	$(CXX) $(LDFLAGS) $^ -L$(LIBNX)/lib -lnx -o $@

$(BUILD)/%.o: source/%.cpp Makefile | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD) $(TARGET).nro
