#pragma once
#include <compare>
#include <cstdlib>
#include <string>

#ifndef APP_VERSION
#define APP_VERSION "0.0.0"
#endif

struct Version {
    int major = 0, minor = 0, micro = 0;
    auto operator<=>(const Version &) const = default;

    // Accepts "v1.2.3" and "1.2.3"; missing parts are 0
    static Version Parse(const std::string &text) {
        Version version;
        int *parts[] = {&version.major, &version.minor, &version.micro};
        const char *cursor = text.c_str();
        if (*cursor == 'v' || *cursor == 'V')
            cursor++;
        for (int *part : parts) {
            char *end = nullptr;
            *part = static_cast<int>(std::strtol(cursor, &end, 10));
            if (end == cursor || *end != '.')
                break;
            cursor = end + 1;
        }
        return version;
    }
    std::string Text() const { return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(micro); }
};

// Newest firmware covered by the Bluetooth patches in the package, and the Atmosphere version it needs
constexpr Version MaxFirmware{23, 6, 0};
constexpr Version MinAtmosphereForMaxFirmware{1, 12, 3};
