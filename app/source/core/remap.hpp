// Button remapping for wired pads, stored in the pad's own [vid-pid] section of the sys-con configuration.
#pragma once
#include <array>
#include <string>
#include <vector>

#include "ini.hpp"

namespace remap {

struct Function {
    const char *key;   // Name in config.ini
    const char *label; // Name on screen
};
constexpr std::array<Function, 18> Functions = {{{"a", "A"}, {"b", "B"}, {"x", "X"}, {"y", "Y"}, {"l", "L"}, {"r", "R"},
    {"zl", "ZL"}, {"zr", "ZR"}, {"minus", "-"}, {"plus", "+"}, {"lstick_click", "L3"}, {"rstick_click", "R3"},
    {"dpad_up", "D-pad Up"}, {"dpad_down", "D-pad Down"}, {"dpad_left", "D-pad Left"}, {"dpad_right", "D-pad Right"},
    {"home", "HOME"}, {"capture", "Capture"}}};
constexpr int Count = static_cast<int>(Functions.size());
constexpr int None = -1;

struct Pad {
    std::string id;   // "045e-02ea"
    std::string name;
    bool seen = false;     // Found in the sys-con log
    bool remapped = false;
};

// Pads found in the log come first, most recent first, then the other ones known to the configuration
std::vector<Pad> ListPads(const Ini &config, const std::string &log);

struct Mapping {
    std::array<std::string, Count> original; // What each physical button is bound to, named after its original function
    std::array<std::string, Count> current;

    bool HasButton(int button) const { return !original[button].empty(); }
    int FunctionOf(int button) const; // None when the binding was edited by hand
    bool IsChanged() const { return original != current; }
    // The button that had this function takes over the old one, so no function is ever lost
    void Assign(int button, int function);
};

Mapping Load(const Ini &config, const std::string &id, const std::string &log);
bool Save(const std::string &id, const Mapping &mapping, const std::string &log);
bool Reset(const std::string &id);

} // namespace remap
