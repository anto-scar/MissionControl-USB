#include "platform_host.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>

#include "../source/ui/canvas.hpp"

FakeConsole g_console;
static std::vector<uint32_t> g_frame;

namespace platform {
bool Init() { return true; }
void Exit() {}
bool Running() { return true; }
void Poll(Input *input) {
    if (!g_console.inputs.empty()) {
        *input = g_console.inputs.front();
        g_console.inputs.pop_front();
    }
}
void Present(const uint32_t *pixels) {
    g_frame.assign(pixels, pixels + canvas::Width * canvas::Height);
    g_console.seconds += 1.0 / 60;
}
bool LoadFont(const uint8_t **data) {
    static std::vector<char> font;
    std::ifstream file("C:/Windows/Fonts/segoeui.ttf", std::ios::binary);
    if (!file)
        file.open("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", std::ios::binary);
    font.assign(std::istreambuf_iterator<char>(file), {});
    *data = reinterpret_cast<const uint8_t *>(font.data());
    return !font.empty();
}
double Seconds() { return g_console.seconds; }
std::string Timestamp() { return g_console.timestamp; }
std::vector<Pad> Pads() { return g_console.pads; }
void Rumble(int slot, bool on) { g_console.rumble[slot] = on; }
Motion ReadMotion(int slot) { return g_console.motion[slot]; }
void StopSensors() {}
bool ShowPairing() { return false; }
Version FirmwareVersion() { return g_console.firmware; }
Version AtmosphereVersion() { return g_console.atmosphere; }
bool IsModuleRunning(const Module &) { return g_console.modulesRunning; }
bool GetModulePaused(const Module &module, bool *paused) { return *paused = g_console.paused[&module], g_console.canPause; }
bool SetModulePaused(const Module &module, bool paused) { return g_console.paused[&module] = paused, g_console.canPause; }
bool ReloadBluetooth() { return g_console.bluetoothReloads++, g_console.canPause; }
bool GetWired(bool *enabled) { return *enabled = g_console.wired, true; }
bool SetWired(bool enabled) { return g_console.wired = enabled, true; }
bool Download(const std::string &url, const std::function<bool(const char *, size_t)> &onData, const std::function<bool()> &onIdle) {
    const auto found = g_console.web.find(url);
    if (found == g_console.web.end())
        return false;
    for (size_t at = 0; at < found->second.size(); at += 65536) {
        if (!onIdle() || !onData(found->second.data() + at, std::min<size_t>(65536, found->second.size() - at)))
            return false;
    }
    return true;
}
void KeepAwake(bool enabled) { g_console.awake = enabled; }
} // namespace platform

bool SavePicture(const std::string &path) {
    FILE *file = fopen(path.c_str(), "wb");
    if (!file)
        return false;
    fprintf(file, "P6\n%d %d\n255\n", canvas::Width, canvas::Height);
    for (const uint32_t pixel : g_frame)
        fwrite(&pixel, 1, 3, file);
    return fclose(file) == 0;
}
