#pragma once

#include "config_handler.h"
#include "IFileManager.h"
namespace syscon::usb
{
    int Initialize(IFileManager &fileManager, const syscon::config::GlobalConfig &config);
    void Exit();

    // Paused, every device is released, as before sleep, and none is taken until SetPaused(false).
    void SetPaused(bool paused);
} // namespace syscon::usb
