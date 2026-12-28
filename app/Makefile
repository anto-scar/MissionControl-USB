# Builds controller-manager.nro.
# Requires devkitA64, libnx and switch-tools (pacman group: switch-dev), plus switch-curl and switch-zlib.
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

PORTLIBS := $(DEVKITPRO)/portlibs/switch
ARCH     := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CXXFLAGS := -std=gnu++20 -g -Wall -Wextra -Wno-missing-field-initializers -O2 -ffunction-sections -fdata-sections \
            -fno-rtti -fno-exceptions $(ARCH) -D__SWITCH__ -DAPP_VERSION='"$(APP_VERSION)"' \
            -isystem $(LIBNX)/include -isystem $(PORTLIBS)/include
LDFLAGS  := -specs=$(LIBNX)/switch.specs -g $(ARCH) -Wl,--gc-sections
LIBS     := -L$(PORTLIBS)/lib -L$(LIBNX)/lib -lcurl -lz -lnx
SOURCES  := $(wildcard source/*.cpp source/*/*.cpp)
OBJECTS  := $(patsubst source/%.cpp,$(BUILD)/%.o,$(SOURCES))

.PHONY: all clean

all: $(TARGET).nro

$(TARGET).nro: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).nacp icon.jpg
	elf2nro $< $@ --icon=icon.jpg --nacp=$(BUILD)/$(TARGET).nacp

$(BUILD)/$(TARGET).nacp: Makefile ../VERSION
	@mkdir -p $(dir $@)
	nacptool --create "$(APP_TITLE)" "$(APP_AUTHOR)" "$(APP_VERSION)" $@

$(BUILD)/$(TARGET).elf: $(OBJECTS)
	$(CXX) $(LDFLAGS) $^ $(LIBS) -o $@

$(BUILD)/%.o: source/%.cpp Makefile ../VERSION
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

clean:
	rm -rf $(BUILD) $(TARGET).nro

-include $(OBJECTS:.o=.d)
