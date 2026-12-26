#pragma once
#include <memory>

#include "../ui/app.hpp"

namespace pages {

constexpr int Count = 9;
Text Name(int index);
std::unique_ptr<Page> Create(int index);
void OnStart(); // Checks made once, when the app opens

std::unique_ptr<Page> Status();
std::unique_ptr<Page> Controllers();
std::unique_ptr<Page> ControllerTest();
std::unique_ptr<Page> BluetoothSettings();
std::unique_ptr<Page> UsbSettings();
std::unique_ptr<Page> RemapPads();
std::unique_ptr<Page> Logs();
std::unique_ptr<Page> Backups();
std::unique_ptr<Page> Updates();
std::unique_ptr<Page> Settings();

std::string KindName(platform::PadKind kind);
std::string LinkName(platform::PadLink link);
std::string SlotName(int slot);
std::string BatteryText(const platform::Pad &pad);

} // namespace pages
