#include "platform.hpp"

#include <curl/curl.h>
#include <switch.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <ctime>

#include "../ui/canvas.hpp"
#include "live_switch.hpp"
#include "pads_switch.hpp"

namespace platform {

namespace {

using pads::Ids;
using pads::SlotCount;

PadState g_all;             // Every controller together, for the menus
PadState g_pads[SlotCount];
PadRepeater g_repeater;
Framebuffer g_framebuffer;
bool g_hasNetwork = false;

struct Sensors {
    int slot = -1;
    HidNpadStyleTag style = HidNpadStyleTag_NpadFullKey;
    HidSixAxisSensorHandle handles[2];
    int count = 0;
} g_sensors;

struct Buttons {
    u64 from;
    uint32_t to;
};
constexpr Buttons ButtonMap[] = {
    {HidNpadButton_A, A}, {HidNpadButton_B, B}, {HidNpadButton_X, X}, {HidNpadButton_Y, Y}, {HidNpadButton_L, L}, {HidNpadButton_R, R},
    {HidNpadButton_ZL, ZL}, {HidNpadButton_ZR, ZR}, {HidNpadButton_Plus, Plus}, {HidNpadButton_Minus, Minus},
    {HidNpadButton_StickL, L3}, {HidNpadButton_StickR, R3}, {HidNpadButton_Up, Up}, {HidNpadButton_Down, Down},
    {HidNpadButton_Left, Left}, {HidNpadButton_Right, Right}, {HidNpadButton_LeftSL | HidNpadButton_RightSL, SL},
    {HidNpadButton_LeftSR | HidNpadButton_RightSR, SR}};

uint32_t Convert(u64 buttons) {
    uint32_t result = 0;
    for (const Buttons &entry : ButtonMap)
        if (buttons & entry.from)
            result |= entry.to;
    return result;
}

uint32_t ConvertForMenus(u64 buttons) {
    uint32_t result = Convert(buttons) & ~(Up | Down | Left | Right);
    if (buttons & HidNpadButton_AnyUp) result |= Up;
    if (buttons & HidNpadButton_AnyDown) result |= Down;
    if (buttons & HidNpadButton_AnyLeft) result |= Left;
    if (buttons & HidNpadButton_AnyRight) result |= Right;
    return result;
}

bool StyleOf(int slot, HidNpadStyleTag *out) { return pads::Style(padGetStyleSet(&g_pads[slot]), out); }

} // namespace

bool Init() {
    padConfigureInput(8, HidNpadStyleSet_NpadStandard);
    padInitializeAny(&g_all);
    for (int i = 0; i < SlotCount; i++)
        padInitialize(&g_pads[i], Ids[i]);
    padRepeaterInitialize(&g_repeater, 24, 5);
    hidInitializeTouchScreen();
    setsysInitialize();
    pmdmntInitialize();
    if (R_FAILED(plInitialize(PlServiceType_User)))
        return false;
    if (R_FAILED(framebufferCreate(&g_framebuffer, nwindowGetDefault(), canvas::Width, canvas::Height, PIXEL_FORMAT_RGBA_8888, 2)))
        return false;
    return R_SUCCEEDED(framebufferMakeLinear(&g_framebuffer));
}

void Exit() {
    StopSensors();
    if (g_hasNetwork) {
        curl_global_cleanup();
        socketExit();
    }
    framebufferClose(&g_framebuffer);
    plExit();
    pmdmntExit();
    setsysExit();
}

bool Running() { return appletMainLoop(); }

void Poll(Input *input) {
    padUpdate(&g_all);
    for (PadState &pad : g_pads)
        padUpdate(&pad);
    const u64 held = padGetButtons(&g_all);
    padRepeaterUpdate(&g_repeater, held & (HidNpadButton_AnyUp | HidNpadButton_AnyDown | HidNpadButton_AnyLeft | HidNpadButton_AnyRight));
    input->down = ConvertForMenus(padGetButtonsDown(&g_all) | padRepeaterGetButtons(&g_repeater));
    input->held = ConvertForMenus(held);

    static int lastX = 0, lastY = 0;
    HidTouchScreenState touch = {};
    if (hidGetTouchScreenStates(&touch, 1) && touch.count > 0) {
        input->touching = true;
        lastX = static_cast<int>(touch.touches[0].x);
        lastY = static_cast<int>(touch.touches[0].y);
    }
    input->x = lastX;
    input->y = lastY;
}

void Present(const uint32_t *pixels) {
    u32 stride = 0;
    u8 *target = static_cast<u8 *>(framebufferBegin(&g_framebuffer, &stride));
    for (int y = 0; y < canvas::Height; y++)
        std::memcpy(target + y * stride, pixels + y * canvas::Width, canvas::Width * sizeof(uint32_t));
    framebufferEnd(&g_framebuffer);
}

bool LoadFont(const uint8_t **data) {
    PlFontData font;
    if (R_FAILED(plGetSharedFontByType(&font, PlSharedFontType_Standard)))
        return false;
    *data = static_cast<const uint8_t *>(font.address);
    return true;
}

double Seconds() { return static_cast<double>(armTicksToNs(armGetSystemTick())) / 1e9; }

std::string Timestamp() {
    const time_t now = time(nullptr);
    tm local = {};
    localtime_r(&now, &local);
    char text[32];
    strftime(text, sizeof(text), "%Y-%m-%d %H.%M.%S", &local);
    return text;
}

std::vector<Pad> Pads() {
    std::vector<Pad> result;
    for (int slot = 0; slot < SlotCount; slot++) {
        HidNpadStyleTag style;
        if (!padIsConnected(&g_pads[slot]) || !StyleOf(slot, &style))
            continue;
        Pad pad = pads::Describe(slot, style);
        pad.buttons = Convert(padGetButtons(&g_pads[slot]));
        const HidAnalogStickState left = padGetStickPos(&g_pads[slot], 0), right = padGetStickPos(&g_pads[slot], 1);
        constexpr float Max = JOYSTICK_MAX;
        pad.leftX = std::clamp(left.x / Max, -1.0f, 1.0f);
        pad.leftY = std::clamp(left.y / Max, -1.0f, 1.0f);
        pad.rightX = std::clamp(right.x / Max, -1.0f, 1.0f);
        pad.rightY = std::clamp(right.y / Max, -1.0f, 1.0f);
        result.push_back(pad);
    }
    return result;
}

void Rumble(int slot, bool on) {
    HidNpadStyleTag style;
    if (slot < 0 || slot >= SlotCount || !StyleOf(slot, &style))
        return;
    const s32 count = style == HidNpadStyleTag_NpadJoyLeft || style == HidNpadStyleTag_NpadJoyRight ? 1 : 2;
    HidVibrationDeviceHandle handles[2];
    if (R_FAILED(hidInitializeVibrationDevices(handles, count, Ids[slot], style)))
        return;
    const float strength = on ? 0.6f : 0.0f;
    const HidVibrationValue value = {.amp_low = strength, .freq_low = 160.0f, .amp_high = strength, .freq_high = 320.0f};
    const HidVibrationValue values[2] = {value, value};
    hidSendVibrationValues(handles, values, count);
}

void StopSensors() {
    for (int i = 0; i < g_sensors.count; i++)
        hidStopSixAxisSensor(g_sensors.handles[i]);
    g_sensors = {};
}

Motion ReadMotion(int slot) {
    HidNpadStyleTag style;
    if (slot < 0 || slot >= SlotCount || !StyleOf(slot, &style))
        return {};
    if (g_sensors.slot != slot || g_sensors.style != style) {
        StopSensors();
        g_sensors.slot = slot;
        g_sensors.style = style;
        const s32 count = style == HidNpadStyleTag_NpadJoyDual ? 2 : 1;
        if (R_SUCCEEDED(hidGetSixAxisSensorHandles(g_sensors.handles, count, Ids[slot], style))) {
            g_sensors.count = count;
            for (int i = 0; i < count; i++)
                hidStartSixAxisSensor(g_sensors.handles[i]);
        }
    }
    if (g_sensors.count == 0)
        return {};
    // For a pair, the right Joy-Con is the one usually held for motion
    HidSixAxisSensorState state = {};
    if (!hidGetSixAxisSensorStates(g_sensors.handles[g_sensors.count - 1], &state, 1))
        return {};
    Motion motion;
    motion.accel[0] = state.acceleration.x;
    motion.accel[1] = state.acceleration.y;
    motion.accel[2] = state.acceleration.z;
    motion.gyro[0] = state.angular_velocity.x;
    motion.gyro[1] = state.angular_velocity.y;
    motion.gyro[2] = state.angular_velocity.z;
    motion.valid = std::any_of(motion.accel, motion.accel + 3, [](float v) { return v != 0; });
    return motion;
}

bool ShowPairing() {
    HidLaControllerSupportArg arg;
    hidLaCreateControllerSupportArg(&arg);
    arg.hdr.player_count_max = 8;
    HidLaControllerSupportResultInfo info = {};
    return R_SUCCEEDED(hidLaShowControllerSupport(&info, &arg));
}

Version FirmwareVersion() {
    static const Version version = [] {
        SetSysFirmwareVersion firmware = {};
        return R_SUCCEEDED(setsysGetFirmwareVersion(&firmware)) ? Version{firmware.major, firmware.minor, firmware.micro} : Version{};
    }();
    return version;
}

Version AtmosphereVersion() {
    static const Version version = [] {
        // Extension of the secure monitor made by Atmosphere: the version is in the top bytes
        constexpr u32 ExosphereApiVersion = 65000;
        u64 value = 0;
        if (R_FAILED(splInitialize()))
            return Version{};
        const Result rc = splGetConfig(static_cast<SplConfigItem>(ExosphereApiVersion), &value);
        splExit();
        if (R_FAILED(rc))
            return Version{};
        return Version{static_cast<int>(value >> 56 & 0xFF), static_cast<int>(value >> 48 & 0xFF), static_cast<int>(value >> 40 & 0xFF)};
    }();
    return version;
}

bool IsModuleRunning(const Module &module) { return live::IsRunning(module); }
bool GetModulePaused(const Module &module, bool *paused) { return live::GetModulePaused(module, paused); }
bool SetModulePaused(const Module &module, bool paused) { return live::SetModulePaused(module, paused); }
bool ReloadBluetooth() { return live::ReloadBluetooth(); }

bool GetWired(bool *enabled) { return R_SUCCEEDED(setsysGetUsbFullKeyEnableFlag(enabled)); }
bool SetWired(bool enabled) { return R_SUCCEEDED(setsysSetUsbFullKeyEnableFlag(enabled)); }

bool Download(const std::string &url, const std::function<bool(const char *, size_t)> &onData, const std::function<bool()> &onIdle) {
    if (!g_hasNetwork) {
        if (R_FAILED(socketInitializeDefault()))
            return false;
        if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) {
            socketExit();
            return false;
        }
        g_hasNetwork = true;
    }
    CURL *curl = curl_easy_init();
    if (!curl)
        return false;

    struct Callbacks {
        const std::function<bool(const char *, size_t)> &data;
        const std::function<bool()> &idle;
        double lastIdle;
    } callbacks{onData, onIdle, 0};
    const auto write = +[](char *data, size_t size, size_t count, void *user) -> size_t {
        return static_cast<Callbacks *>(user)->data(data, size * count) ? size * count : 0;
    };
    const auto progress = +[](void *user, curl_off_t, curl_off_t, curl_off_t, curl_off_t) -> int {
        Callbacks &state = *static_cast<Callbacks *>(user);
        if (Seconds() - state.lastIdle < 0.05) // Drawing on every call would slow the download down
            return 0;
        state.lastIdle = Seconds();
        return state.idle() ? 0 : 1;
    };

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "joynexus/" APP_VERSION);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);
    curl_easy_setopt(curl, CURLOPT_PROTOCOLS, static_cast<long>(CURLPROTO_HTTPS));
    curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS, static_cast<long>(CURLPROTO_HTTPS));
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
    curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 100L);
    curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 20L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &callbacks);
    curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, progress);
    curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &callbacks);
    const CURLcode rc = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    return rc == CURLE_OK;
}

void KeepAwake(bool enabled) { appletSetAutoSleepDisabled(enabled); }

} // namespace platform
