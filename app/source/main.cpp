// Controller Manager: control app for Mission Control (Bluetooth) and sys-con (USB).
#include <switch.h>
#include <sys/stat.h>
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

constexpr const char *Reset = "\x1b[0m";
constexpr const char *Green = "\x1b[32;1m";
constexpr const char *Red = "\x1b[31;1m";
constexpr const char *Yellow = "\x1b[33;1m";
constexpr const char *Cyan = "\x1b[36;1m";
constexpr const char *Inverse = "\x1b[7m";

constexpr int Columns = 80;
constexpr int Rows = 45;

constexpr const char *McConfigPath = "/config/MissionControl/missioncontrol.ini";
constexpr const char *McLogPath = "/config/MissionControl/log.txt";
constexpr const char *UsbConfigPath = "/config/sys-con/config.ini";
constexpr const char *UsbLogPath = "/config/sys-con/log.txt";

struct Module {
    const char *name;
    u64 programId;
    std::string Directory() const {
        char path[64];
        snprintf(path, sizeof(path), "/atmosphere/contents/%016lx", programId);
        return path;
    }
    std::string Flag() const { return Directory() + "/flags/boot2.flag"; }
};

const Module Bluetooth{"Mission Control (Bluetooth)", 0x010000000000bd00};
const Module Usb{"sys-con (USB)", 0x690000000000000D};

PadState g_pad;                 // All controllers combined, used by the menus
std::string g_message;          // Last result, shown at the bottom of the menu
bool g_needsReboot = false;

// ---------------------------------------------------------------- files

bool Exists(const std::string &path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

bool ReadFile(const std::string &path, std::string *out) {
    out->clear();
    FILE *file = fopen(path.c_str(), "rb");
    if (!file)
        return false;
    char buffer[4096];
    size_t count;
    while ((count = fread(buffer, 1, sizeof(buffer), file)) > 0)
        out->append(buffer, count);
    const bool ok = !ferror(file);
    fclose(file);
    return ok;
}

// Writes to a temporary file and swaps it in only once complete: an interrupted write never loses the configuration.
bool WriteFile(const std::string &path, const std::string &content) {
    const std::string temporary = path + ".tmp";
    const std::string backup = path + ".bak";

    FILE *file = fopen(temporary.c_str(), "wb");
    if (!file)
        return false;
    const bool written = fwrite(content.data(), 1, content.size(), file) == content.size();
    if ((fclose(file) != 0) || !written) {
        remove(temporary.c_str());
        return false;
    }

    remove(backup.c_str());
    const bool existed = Exists(path);
    if (existed && rename(path.c_str(), backup.c_str()) != 0)
        return false;
    if (rename(temporary.c_str(), path.c_str()) != 0) {
        if (existed)
            rename(backup.c_str(), path.c_str());
        return false;
    }
    return true;
}

std::vector<std::string> SplitLines(const std::string &text) {
    std::vector<std::string> lines;
    size_t start = 0;
    while (start < text.size()) {
        size_t end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        lines.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    return lines;
}

// ---------------------------------------------------------------- ini

std::string Trim(const std::string &text) {
    const size_t first = text.find_first_not_of(" \t\r");
    if (first == std::string::npos)
        return "";
    return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

bool IsSection(const std::string &line, std::string *name) {
    const std::string trimmed = Trim(line);
    if (trimmed.empty() || trimmed[0] != '[')
        return false;
    const size_t end = trimmed.find(']');
    if (end == std::string::npos)
        return false;
    *name = trimmed.substr(1, end - 1);
    return true;
}

bool IsKey(const std::string &line, const std::string &key, std::string *value) {
    const size_t equals = line.find('=');
    if (equals == std::string::npos || Trim(line.substr(0, equals)) != key)
        return false;
    *value = Trim(line.substr(equals + 1));
    return true;
}

std::string GetIni(const char *path, const std::string &section, const std::string &key, const std::string &fallback) {
    std::string text, current, name, value;
    if (!ReadFile(path, &text))
        return fallback;
    for (const std::string &line : SplitLines(text)) {
        if (IsSection(line, &name))
            current = name;
        else if (current == section && IsKey(line, key, &value))
            return value;
    }
    return fallback;
}

// Changes a single key and leaves the rest of the file untouched, comments included.
bool SetIni(const char *path, const std::string &section, const std::string &key, const std::string &newValue) {
    std::string text, current, name, value;
    if (Exists(path) && !ReadFile(path, &text))
        return false;

    std::vector<std::string> lines = SplitLines(text);
    const std::string entry = key + "=" + newValue;
    int sectionLine = -1;
    bool replaced = false;
    for (size_t i = 0; i < lines.size() && !replaced; i++) {
        if (IsSection(lines[i], &name)) {
            current = name;
            if (current == section && sectionLine < 0)
                sectionLine = static_cast<int>(i);
        } else if (current == section && IsKey(lines[i], key, &value)) {
            lines[i] = entry;
            replaced = true;
        }
    }
    if (!replaced) {
        if (sectionLine < 0) {
            lines.push_back("[" + section + "]");
            sectionLine = static_cast<int>(lines.size()) - 1;
        }
        lines.insert(lines.begin() + sectionLine + 1, entry);
    }

    std::string result;
    for (const std::string &line : lines)
        result += line + "\n";
    return WriteFile(path, result);
}

// ---------------------------------------------------------------- screen and input

void Print(int row, const char *format, ...) __attribute__((format(printf, 2, 3)));
void Print(int row, const char *format, ...) {
    printf("\x1b[%d;1H\x1b[2K", row);
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("%s", Reset);
}

void Header(const char *title) {
    consoleClear();
    Print(1, "%s Controller Manager - %s", Cyan, title);
    Print(2, "%s", std::string(Columns - 1, '-').c_str());
}

u64 Pressed() {
    padUpdate(&g_pad);
    return padGetButtonsDown(&g_pad);
}

bool IsUp(u64 down) { return down & HidNpadButton_AnyUp; }
bool IsDown(u64 down) { return down & HidNpadButton_AnyDown; }

// ---------------------------------------------------------------- modules

bool IsRunning(const Module &module) {
    u64 pid = 0;
    return R_SUCCEEDED(pmdmntGetProcessId(&pid, module.programId));
}

void ToggleModule(const Module &module) {
    if (!Exists(module.Directory())) {
        g_message = std::string(module.name) + " is not installed.";
        return;
    }

    const std::string flag = module.Flag();
    bool ok;
    const bool enable = !Exists(flag);
    if (enable) {
        mkdir((module.Directory() + "/flags").c_str(), 0777);
        FILE *file = fopen(flag.c_str(), "wb");
        ok = file && fclose(file) == 0;
    } else {
        ok = remove(flag.c_str()) == 0;
    }

    if (ok) {
        g_message = std::string(module.name) + (enable ? ": will start with the console." : ": will no longer start.");
        g_needsReboot = true;
    } else {
        g_message = "Error: cannot write to the SD card.";
    }
}

void PrintModule(int row, const Module &module, bool selected) {
    const bool installed = Exists(module.Directory());
    const bool running = installed && IsRunning(module);
    const bool enabled = installed && Exists(module.Flag());
    Print(row, "%s %-32s%s %s%-16s%s %s", selected ? Inverse : "", module.name, Reset,
          running ? Green : Red, !installed ? "not installed" : running ? "running" : "stopped", Reset,
          !installed ? "" : enabled ? "autostart: ON" : "autostart: OFF");
}

// ---------------------------------------------------------------- page: controller test

std::string ButtonNames(u64 buttons) {
    static const struct {
        u64 mask;
        const char *name;
    } Names[] = {
        {HidNpadButton_A, "A"}, {HidNpadButton_B, "B"}, {HidNpadButton_X, "X"}, {HidNpadButton_Y, "Y"},
        {HidNpadButton_L, "L"}, {HidNpadButton_R, "R"}, {HidNpadButton_ZL, "ZL"}, {HidNpadButton_ZR, "ZR"},
        {HidNpadButton_Plus, "+"}, {HidNpadButton_Minus, "-"}, {HidNpadButton_StickL, "L3"}, {HidNpadButton_StickR, "R3"},
        {HidNpadButton_Up, "Up"}, {HidNpadButton_Down, "Down"}, {HidNpadButton_Left, "Left"}, {HidNpadButton_Right, "Right"},
        {HidNpadButton_LeftSL | HidNpadButton_RightSL, "SL"}, {HidNpadButton_LeftSR | HidNpadButton_RightSR, "SR"},
    };
    std::string text;
    for (const auto &entry : Names)
        if (buttons & entry.mask)
            text += std::string(entry.name) + " ";
    return text.empty() ? "(none)" : text;
}

const char *StyleName(u32 style) {
    if (style & HidNpadStyleTag_NpadFullKey)
        return "Pro Controller";
    if (style & HidNpadStyleTag_NpadHandheld)
        return "Handheld";
    if (style & HidNpadStyleTag_NpadJoyDual)
        return "Joy-Con (pair)";
    if (style & HidNpadStyleTag_NpadJoyLeft)
        return "Joy-Con (L)";
    if (style & HidNpadStyleTag_NpadJoyRight)
        return "Joy-Con (R)";
    return "Other";
}

const char *InterfaceName(HidNpadIdType id) {
    u8 type = 0;
    if (R_FAILED(hidGetNpadInterfaceType(id, &type)))
        return "?";
    switch (type) {
        case HidNpadInterfaceType_Bluetooth:
            return "Bluetooth";
        case HidNpadInterfaceType_Rail:
            return "Rails";
        case HidNpadInterfaceType_USB:
            return "USB";
        default:
            return "Other";
    }
}

void TestPage() {
    static const HidNpadIdType Ids[] = {
        HidNpadIdType_No1, HidNpadIdType_No2, HidNpadIdType_No3, HidNpadIdType_No4, HidNpadIdType_No5,
        HidNpadIdType_No6, HidNpadIdType_No7, HidNpadIdType_No8, HidNpadIdType_Handheld};
    constexpr int Count = sizeof(Ids) / sizeof(Ids[0]);

    PadState pads[Count];
    u64 seen[Count] = {};
    for (int i = 0; i < Count; i++)
        padInitialize(&pads[i], Ids[i]);

    Header("controller test");
    while (appletMainLoop()) {
        padUpdate(&g_pad);
        const u64 held = padGetButtons(&g_pad);
        if ((held & HidNpadButton_Plus) && (held & HidNpadButton_Minus))
            break;

        int row = 4;
        for (int i = 0; i < Count; i++) {
            padUpdate(&pads[i]);
            const std::string label = Ids[i] == HidNpadIdType_Handheld ? "Handheld" : "Player " + std::to_string(i + 1);
            if (!padIsConnected(&pads[i])) {
                seen[i] = 0;
                Print(row++, " %-12s -", label.c_str());
                for (int line = 0; line < 3; line++)
                    Print(row++, " ");
                continue;
            }

            const u64 buttons = padGetButtons(&pads[i]);
            seen[i] |= buttons;
            const HidAnalogStickState left = padGetStickPos(&pads[i], 0);
            const HidAnalogStickState right = padGetStickPos(&pads[i], 1);
            Print(row++, "%s %-12s %s, %s", Green, label.c_str(), StyleName(padGetStyleSet(&pads[i])), InterfaceName(Ids[i]));
            Print(row++, "   Pressed:  %s%s", Yellow, ButtonNames(buttons).c_str());
            Print(row++, "   Tested:   %s", ButtonNames(seen[i]).c_str());
            Print(row++, "   Sticks:   left %+4d %+4d   right %+4d %+4d",
                  left.x * 100 / JOYSTICK_MAX, left.y * 100 / JOYSTICK_MAX, right.x * 100 / JOYSTICK_MAX, right.y * 100 / JOYSTICK_MAX);
        }
        Print(Rows - 1, "%s Hold + and - together to go back", Cyan);
        consoleUpdate(NULL);
    }

    // Wait for release, otherwise + would also close the menu.
    while (appletMainLoop()) {
        padUpdate(&g_pad);
        if (!(padGetButtons(&g_pad) & (HidNpadButton_Plus | HidNpadButton_Minus)))
            break;
        consoleUpdate(NULL);
    }
}

// ---------------------------------------------------------------- page: log

void LogPage(const char *title, const char *path) {
    std::string text;
    if (!ReadFile(path, &text)) {
        g_message = std::string("Log not found: ") + path;
        return;
    }

    std::vector<std::string> lines;
    for (const std::string &line : SplitLines(text)) {
        std::string clean;
        for (const char c : line)
            if (c != '\r')
                clean += (static_cast<unsigned char>(c) < 0x20) ? ' ' : c;
        do {
            lines.push_back(clean.substr(0, Columns - 1));
            clean = clean.size() > Columns - 1 ? "  " + clean.substr(Columns - 1) : "";
        } while (!clean.empty());
    }

    constexpr int Visible = Rows - 6;
    const int last = std::max(0, static_cast<int>(lines.size()) - Visible);
    int top = last;
    bool redraw = true;
    Header(title);
    while (appletMainLoop()) {
        const u64 down = Pressed();
        const int before = top;
        if (down & HidNpadButton_B)
            break;
        if (IsUp(down))
            top -= 5;
        if (IsDown(down))
            top += 5;
        if (down & HidNpadButton_L)
            top = 0;
        if (down & HidNpadButton_R)
            top = last;
        top = std::clamp(top, 0, last);
        if (redraw || top != before) {
            for (int i = 0; i < Visible; i++)
                Print(4 + i, "%s", top + i < static_cast<int>(lines.size()) ? lines[top + i].c_str() : " ");
            Print(Rows - 1, "%s Up/Down: scroll   L: top   R: bottom   B: back   (%d lines)", Cyan, static_cast<int>(lines.size()));
            redraw = false;
        }
        consoleUpdate(NULL);
    }
}

// ---------------------------------------------------------------- menu

void PairPage() {
    HidLaControllerSupportArg arg;
    hidLaCreateControllerSupportArg(&arg);
    arg.hdr.player_count_max = 8;
    HidLaControllerSupportResultInfo info = {};
    const Result rc = hidLaShowControllerSupport(&info, &arg);
    if (R_FAILED(rc)) {
        char text[96];
        snprintf(text, sizeof(text), "Could not open the pairing screen (0x%x). Use the HOME Menu.", rc);
        g_message = text;
    } else {
        g_message = "Connected controllers: " + std::to_string(info.player_count);
    }
}

void ToggleWired() {
    bool enabled = false;
    if (R_FAILED(setsysGetUsbFullKeyEnableFlag(&enabled)) || R_FAILED(setsysSetUsbFullKeyEnableFlag(!enabled))) {
        g_message = "Error: the console setting was not changed.";
        return;
    }
    g_message = "Setting changed: unplug and reconnect the controller.";
}

void ToggleRumble() {
    const bool rumble = GetIni(UsbConfigPath, "global", "mode", "hiddbg") == "mitm";
    if (!Exists(UsbConfigPath)) {
        g_message = "sys-con config.ini not found.";
    } else if (SetIni(UsbConfigPath, "global", "mode", rumble ? "hiddbg" : "mitm")) {
        g_message = rumble ? "USB rumble off." : "USB rumble on.";
        g_needsReboot = true;
    } else {
        g_message = "Error: cannot write to the SD card.";
    }
}

void ToggleUsbNintendo() {
    const bool excluded = !GetIni(UsbConfigPath, "global", "discovery_exclude_vidpid", "").empty();
    if (!Exists(UsbConfigPath)) {
        g_message = "sys-con config.ini not found.";
    } else if (SetIni(UsbConfigPath, "global", "discovery_exclude_vidpid", excluded ? "" : "057e-*")) {
        g_message = excluded ? "Wired Switch pads will be handled by sys-con." : "Wired Switch pads will be handled by the console.";
        g_needsReboot = true;
    } else {
        g_message = "Error: cannot write to the SD card.";
    }
}

void ToggleLogging() {
    const bool enabled = GetIni(McConfigPath, "general", "enable_logging", "true") != "false";
    mkdir("/config", 0777);
    mkdir("/config/MissionControl", 0777);
    if (SetIni(McConfigPath, "general", "enable_logging", enabled ? "false" : "true")) {
        g_message = enabled ? "Bluetooth log off." : "Bluetooth log on.";
        g_needsReboot = true;
    } else {
        g_message = "Error: cannot write to the SD card.";
    }
}

const char *OnOff(bool value) { return value ? "ON" : "OFF"; }

enum MenuItem {
    MenuItem_Pair,
    MenuItem_Test,
    MenuItem_BluetoothLog,
    MenuItem_UsbLog,
    MenuItem_Wired,
    MenuItem_UsbNintendo,
    MenuItem_UsbRumble,
    MenuItem_Logging,
    MenuItem_BluetoothModule,
    MenuItem_UsbModule,
    MenuItem_Count,
};

void DrawMenu(int selected) {
    Header("menu");
    const auto item = [selected](int row, int index, const char *text, const char *value) {
        Print(row, "%s %-58s%s %s%s", selected == index ? Inverse : "", text, Reset, Yellow, value);
    };

    bool wired = false;
    const bool hasWired = R_SUCCEEDED(setsysGetUsbFullKeyEnableFlag(&wired));
    const bool hasUsb = Exists(UsbConfigPath);

    item(4, MenuItem_Pair, "Pair or reorder controllers", "");
    item(5, MenuItem_Test, "Test controllers", "");
    item(6, MenuItem_BluetoothLog, "Read the Bluetooth log", "");
    item(7, MenuItem_UsbLog, "Read the USB log", "");

    Print(9, "%s Options", Cyan);
    item(10, MenuItem_Wired, "Pro Controller Wired Communication (console)", hasWired ? OnOff(wired) : "?");
    item(11, MenuItem_UsbNintendo, "Wired Switch pads handled by sys-con",
         hasUsb ? OnOff(GetIni(UsbConfigPath, "global", "discovery_exclude_vidpid", "").empty()) : "?");
    item(12, MenuItem_UsbRumble, "USB controller rumble", hasUsb ? OnOff(GetIni(UsbConfigPath, "global", "mode", "hiddbg") == "mitm") : "?");
    item(13, MenuItem_Logging, "Bluetooth log", OnOff(GetIni(McConfigPath, "general", "enable_logging", "true") != "false"));

    Print(15, "%s Modules (A to enable or disable)", Cyan);
    PrintModule(16, Bluetooth, selected == MenuItem_BluetoothModule);
    PrintModule(17, Usb, selected == MenuItem_UsbModule);

    if (!g_message.empty())
        Print(20, " %s", g_message.c_str());
    if (g_needsReboot)
        Print(21, "%s Restart the console to apply the changes.", Yellow);
    Print(Rows - 1, "%s Up/Down: select   A: open or change   +: exit", Cyan);
}

void Activate(int item) {
    g_message.clear();
    switch (item) {
        case MenuItem_Pair:
            return PairPage();
        case MenuItem_Test:
            return TestPage();
        case MenuItem_BluetoothLog:
            return LogPage("Bluetooth log", McLogPath);
        case MenuItem_UsbLog:
            return LogPage("USB log", UsbLogPath);
        case MenuItem_Wired:
            return ToggleWired();
        case MenuItem_UsbNintendo:
            return ToggleUsbNintendo();
        case MenuItem_UsbRumble:
            return ToggleRumble();
        case MenuItem_Logging:
            return ToggleLogging();
        case MenuItem_BluetoothModule:
            return ToggleModule(Bluetooth);
        case MenuItem_UsbModule:
            return ToggleModule(Usb);
        default:
            return;
    }
}

} // namespace

int main() {
    consoleInit(NULL);
    padConfigureInput(8, HidNpadStyleSet_NpadStandard);
    padInitializeAny(&g_pad);
    setsysInitialize();
    pmdmntInitialize();

    int selected = 0;
    bool redraw = true;
    while (appletMainLoop()) {
        const u64 down = Pressed();
        if (down & HidNpadButton_Plus)
            break;
        if (IsUp(down)) {
            selected = (selected + MenuItem_Count - 1) % MenuItem_Count;
            redraw = true;
        }
        if (IsDown(down)) {
            selected = (selected + 1) % MenuItem_Count;
            redraw = true;
        }
        if (down & HidNpadButton_A) {
            Activate(selected);
            redraw = true;
        }
        if (redraw) {
            DrawMenu(selected);
            redraw = false;
        }
        consoleUpdate(NULL);
    }

    pmdmntExit();
    setsysExit();
    consoleExit(NULL);
    return 0;
}
