# PC tests: make -j8 -C app/tests   (needs g++ and zlib; PACKAGE is a release zip to install in a temporary folder)
CXX      ?= g++
PACKAGE  ?= ../../MissionControl-USB-v$(shell cat ../../VERSION).zip
OUT      ?= build
CONFIG   := ../../sys-con/src/app/config.ini
CXXFLAGS := -std=gnu++20 -g -O2 -Wall -Wextra -Wno-missing-field-initializers -DAPP_VERSION='"$(shell cat ../../VERSION)"'
APP      := $(filter-out ../source/main.cpp ../source/core/platform_switch.cpp,$(wildcard ../source/*/*.cpp))
SHARED   := $(patsubst ../source/%.cpp,$(OUT)/%.o,$(APP)) $(OUT)/platform_host.o

.PHONY: check
check: $(OUT)/test_core.exe $(OUT)/screens.exe
	rm -rf $(OUT)/sd && mkdir -p $(OUT)/sd
	$(OUT)/test_core.exe $(OUT)/sd $(CONFIG) $(PACKAGE) $(REPLY)

$(OUT)/%.exe: $(OUT)/%.o $(SHARED)
	$(CXX) $^ -lz -o $@

$(OUT)/%.o: ../source/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(OUT)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

.SECONDARY:
-include $(SHARED:.o=.d) $(OUT)/test_core.d $(OUT)/screens.d
