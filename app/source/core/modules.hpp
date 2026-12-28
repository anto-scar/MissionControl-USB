// The two background modules: installed, running, and whether Atmosphere starts them with the console.
#pragma once
#include "files.hpp"
#include "paths.hpp"
#include "strings.hpp"

struct Module {
    Text name;
    const char *directory;
    unsigned long long programId;

    std::string Flag() const { return std::string(directory) + "/flags/boot2.flag"; }
    bool IsInstalled() const { return files::Exists(std::string(directory) + "/exefs.nsp"); }
    bool IsEnabled() const { return files::Exists(Flag()); }
    bool SetEnabled(bool enabled) const {
        if (!enabled)
            return !files::Exists(Flag()) || files::Remove(Flag());
        return files::MakeDirectories(files::Parent(Flag())) && files::Write(Flag(), "");
    }
};

inline constexpr Module BluetoothModule{Text::BluetoothModule, paths::BluetoothModule, 0x010000000000bd00ULL};
inline constexpr Module UsbModule{Text::UsbModule, paths::UsbModule, 0x690000000000000DULL};
