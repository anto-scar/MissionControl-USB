#include "report.hpp"

#include "ini.hpp"
#include "modules.hpp"
#include "platform.hpp"

namespace report {

namespace {

constexpr size_t MaxLogSize = 256 * 1024;

std::string VersionText(const Version &version) { return version == Version{} ? "unknown" : version.Text(); }

std::string ModuleText(const Module &module) {
    if (!module.IsInstalled())
        return "not installed";
    return std::string(platform::IsModuleRunning(module.programId) ? "running" : "stopped") + ", starts with the console: " + (module.IsEnabled() ? "yes" : "no");
}

// Active options only. The Bluetooth address is left out because reports end up in public issues.
std::string Options(const char *path, const char *onlySection) {
    std::string text, result, section;
    if (!files::Read(path, &text))
        return "(file not found)\n";
    for (const std::string &line : SplitLines(text)) {
        const std::string trimmed = Trim(line);
        if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#')
            continue;
        if (trimmed[0] == '[')
            section = Lower(trimmed.substr(1, trimmed.find(']') - 1));
        if (onlySection && section != onlySection)
            continue;
        const bool isPrivate = Lower(trimmed).rfind("host_address", 0) == 0;
        result += (isPrivate ? "host_address=(hidden)" : trimmed) + "\n";
    }
    return result.empty() ? "(defaults)\n" : result;
}

std::string LogText(const char *path) {
    std::string text;
    if (!files::Read(path, &text))
        return "(file not found)\n";
    if (text.size() > MaxLogSize)
        text = "(older lines left out)\n" + text.substr(text.find('\n', text.size() - MaxLogSize) + 1);
    return text + (text.empty() || text.back() != '\n' ? "\n" : "");
}

const char *KindText(platform::PadKind kind) {
    switch (kind) {
        case platform::PadKind::Pro: return "Pro Controller";
        case platform::PadKind::Handheld: return "Handheld";
        case platform::PadKind::JoyConPair: return "Joy-Con pair";
        case platform::PadKind::JoyConLeft: return "Joy-Con (L)";
        case platform::PadKind::JoyConRight: return "Joy-Con (R)";
        default: return "Other";
    }
}

const char *LinkText(platform::PadLink link) {
    switch (link) {
        case platform::PadLink::Bluetooth: return "Bluetooth";
        case platform::PadLink::Rails: return "rails";
        case platform::PadLink::Usb: return "USB";
        default: return "unknown link";
    }
}

} // namespace

std::string Build() {
    std::string text = "MissionControl-USB report\n\n";
    text += "App: " APP_VERSION "\n";
    text += "Firmware: " + VersionText(platform::FirmwareVersion()) + "\n";
    text += "Atmosphere: " + VersionText(platform::AtmosphereVersion()) + "\n";
    text += "Mission Control: " + ModuleText(BluetoothModule) + "\n";
    text += "sys-con: " + ModuleText(UsbModule) + "\n";
    bool wired = false;
    text += std::string("Pro Controller Wired Communication: ") + (!platform::GetWired(&wired) ? "unknown" : wired ? "on" : "off") + "\n";

    text += "\n== Connected controllers ==\n";
    const auto pads = platform::Pads();
    for (const platform::Pad &pad : pads)
        text += (pad.slot == 8 ? std::string("Handheld") : "Player " + std::to_string(pad.slot + 1)) + ": " + KindText(pad.kind) + ", " + LinkText(pad.link) +
                (pad.battery >= 0 ? ", battery " + std::to_string(pad.battery) + "%" : "") + "\n";
    if (pads.empty())
        text += "(none)\n";

    text += "\n== Mission Control options ==\n" + Options(paths::BluetoothConfig, nullptr);
    text += "\n== sys-con options ==\n" + Options(paths::UsbConfig, "global");
    text += "\n== Remapped controllers ==\n";
    const auto remaps = files::List(paths::Remaps);
    for (const std::string &name : remaps)
        text += name.substr(0, name.find('.')) + "\n";
    if (remaps.empty())
        text += "(none)\n";
    text += "\n== Mission Control log ==\n" + LogText(paths::BluetoothLog);
    text += "\n== sys-con log ==\n" + LogText(paths::UsbLog);
    return text;
}

bool Export(std::string *savedPath) {
    *savedPath = std::string(paths::Reports) + "/report " + platform::Timestamp() + ".txt";
    return files::MakeDirectories(paths::Reports) && files::Write(*savedPath, Build());
}

} // namespace report
