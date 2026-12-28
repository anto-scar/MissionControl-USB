// A pretend console, driven by the tests.
#pragma once
#include <deque>
#include <map>

#include "../source/core/platform.hpp"

struct FakeConsole {
    std::vector<platform::Pad> pads;
    std::map<int, platform::Motion> motion;
    Version firmware{23, 6, 0}, atmosphere{1, 12, 3};
    bool wired = false, modulesRunning = true, awake = false;
    bool canPause = true; // False: modules from before v2.1.0
    std::map<const Module *, bool> paused;
    int bluetoothReloads = 0;
    std::map<int, bool> rumble;
    std::deque<platform::Input> inputs;
    std::map<std::string, std::string> web; // Address -> reply
    bool cancelDownload = false;
    double seconds = 0;
    std::string timestamp = "2026-12-26 19.05.30";
};
extern FakeConsole g_console;
bool SavePicture(const std::string &path); // The last frame, as PPM
