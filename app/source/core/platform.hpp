// Everything that needs the console. The PC tests have their own version of these functions.
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "modules.hpp"
#include "version.hpp"

namespace platform {

enum Button : uint32_t {
    A = 1u << 0, B = 1u << 1, X = 1u << 2, Y = 1u << 3, L = 1u << 4, R = 1u << 5, ZL = 1u << 6, ZR = 1u << 7,
    Plus = 1u << 8, Minus = 1u << 9, L3 = 1u << 10, R3 = 1u << 11,
    Up = 1u << 12, Down = 1u << 13, Left = 1u << 14, Right = 1u << 15, SL = 1u << 16, SR = 1u << 17,
};

struct Input {
    uint32_t down = 0; // Pressed in this frame. Directions also come from the sticks and repeat while held
    uint32_t held = 0;
    bool touching = false;
    int x = 0, y = 0; // Last touched point, 1280x720
};

enum class PadKind { Pro, Handheld, JoyConPair, JoyConLeft, JoyConRight, Other };
enum class PadLink { Unknown, Bluetooth, Rails, Usb };

struct Pad {
    int slot = 0; // 0-7 for players 1-8, 8 for handheld
    PadKind kind = PadKind::Other;
    PadLink link = PadLink::Unknown;
    int battery = -1; // Percent, -1 when not reported
    bool charging = false;
    uint32_t buttons = 0;
    float leftX = 0, leftY = 0, rightX = 0, rightY = 0; // -1 to 1
};

struct Motion {
    bool valid = false;
    float accel[3] = {}; // G
    float gyro[3] = {};  // Turns per second
};

bool Init();
void Exit();
bool Running(); // False when the console asks the app to close
void Poll(Input *input);
void Present(const uint32_t *pixels); // 1280x720 RGBA. Waits for the next frame
bool LoadFont(const uint8_t **data);
double Seconds(); // Monotonic
std::string Timestamp(); // "2026-12-26 19.05.30"

std::vector<Pad> Pads();
void Rumble(int slot, bool on);
Motion ReadMotion(int slot); // Starts the sensors of that controller when needed
void StopSensors();
bool ShowPairing();

Version FirmwareVersion();   // 0.0.0 when unknown
Version AtmosphereVersion(); // 0.0.0 when unknown
bool IsModuleRunning(const Module &module);
bool GetModulePaused(const Module &module, bool *paused); // False when it cannot be paused
bool SetModulePaused(const Module &module, bool paused);
bool ReloadBluetooth(); // Makes Mission Control read its options again. They apply to controllers connected from then on
bool GetWired(bool *enabled);
bool SetWired(bool enabled);

// Downloads over HTTPS with certificate checks. The callbacks return false to stop.
bool Download(const std::string &url, const std::function<bool(const char *data, size_t size)> &onData, const std::function<bool()> &onIdle);
void KeepAwake(bool enabled);

} // namespace platform
