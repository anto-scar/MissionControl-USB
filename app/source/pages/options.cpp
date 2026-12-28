// Settings of the two modules, read from and written to their own configuration files.
#include <algorithm>
#include <cstdlib>

#include "../core/files.hpp"
#include "../core/ini.hpp"
#include "../core/paths.hpp"
#include "pages.hpp"

using namespace theme;

namespace {

void SaveOption(const char *path, const char *section, const char *key, const std::string &value) {
    if (!SetIni(path, section, key, value))
        app::Toast(Tr(Text::SdError), app::Tone::Bad);
    else if (path == paths::BluetoothConfig && platform::ReloadBluetooth())
        app::Toast(Tr(Text::ReconnectToApply), app::Tone::Good);
    else
        app::NeedsReboot();
}

// ---------------------------------------------------------------- Mission Control

// Defaults and ranges are the ones of mcmitm_config.cpp
class BluetoothPage : public ListPage {
    std::string Title() const override { return "Bluetooth"; }
    Ini m_ini;

    Row Toggle(const char *section, const char *key, Text title, const char *help = "") {
        const bool on = Lower(m_ini.Get(section, key, "true")) != "false";
        return {.kind = Row::Kind::Toggle, .title = Tr(title), .help = help, .on = on,
                .activate = [=] { SaveOption(paths::BluetoothConfig, section, key, on ? "false" : "true"); }};
    }

    Row Number(const char *key, int fallback, int min, int max, int step, Text title, const char *help, const std::function<std::string(int)> &format) {
        int value = std::atoi(m_ini.Get("misc", key, std::to_string(fallback)).c_str());
        if (value < min || value > max)
            value = fallback;
        return {.kind = Row::Kind::Value, .title = Tr(title), .help = help, .value = format(value),
                .level = static_cast<float>(value - min) / static_cast<float>(max - min), .adjust = [=](int direction) {
                    const int next = std::clamp(value + direction * step, min, max);
                    if (next != value)
                        SaveOption(paths::BluetoothConfig, "misc", key, std::to_string(next));
                }};
    }

    std::vector<Row> Build() override {
        m_ini.Load(paths::BluetoothConfig);
        const auto percent = [](int value) { return std::to_string(value) + "%"; };
        const auto level = [](int value) { return value == 0 ? std::string(Tr(Text::Off)) : std::to_string(value) + " / 9"; };
        const auto strength = [](int value) { return std::to_string(value * 125 / 10) + "%"; };
        const auto plain = [](int value) { return std::to_string(value); };
        const auto header = [](const char *title) { return Row{.kind = Row::Kind::Header, .title = title}; };
        std::string ledMode = m_ini.Get("misc", "dualshock3_led_mode", "0");
        const int led = ledMode == "1" ? 1 : ledMode == "2" ? 2 : 0;

        std::vector<Row> rows;
        rows.push_back(header(Tr(Text::General)));
        rows.push_back(Toggle("general", "enable_rumble", Text::Rumble));
        rows.push_back(Toggle("general", "enable_motion", Text::MotionControls));
        rows.push_back(Toggle("general", "enable_button_combos", Text::ButtonCombos));
        rows.push_back(Number("analog_trigger_activation_threshold", 50, 0, 100, 5, Text::TriggerThreshold, Tr(Text::TriggerThresholdHelp), percent));
        rows.push_back(Toggle("general", "enable_logging", Text::BluetoothLog));
        rows.push_back(header("DualSense (PS5)"));
        rows.push_back(Number("dualsense_lightbar_brightness", 5, 0, 9, 1, Text::Lightbar, "", level));
        rows.push_back(Toggle("misc", "dualsense_enable_player_leds", Text::PlayerLeds));
        rows.push_back(Number("dualsense_vibration_intensity", 4, 1, 8, 1, Text::RumbleStrength, "", strength));
        rows.push_back(Number("dualsense_adaptive_trigger_travel", 0, 0, 100, 5, Text::TriggerTravel, Tr(Text::TriggerTravelHelp), percent));
        rows.push_back(header("DualShock 4 (PS4)"));
        rows.push_back(Number("dualshock4_lightbar_brightness", 5, 0, 9, 1, Text::Lightbar, "", level));
        rows.push_back(Number("dualshock4_polling_rate", 8, 0, 16, 1, Text::PollingRate, Tr(Text::PollingRateHelp), plain));
        rows.push_back(header("DualShock 3 (PS3)"));
        rows.push_back(Toggle("misc", "dualshock3_enable_usb_pairing", Text::UsbPairing));
        const std::vector<std::string> modes = {"Switch", "PS3", Tr(Text::LedHybrid)};
        rows.push_back({.kind = Row::Kind::Value, .title = Tr(Text::LedMode), .value = modes[led], .activate = [=] {
                            app::Pick(Tr(Text::LedMode), modes, led, [](int choice) {
                                SaveOption(paths::BluetoothConfig, "misc", "dualshock3_led_mode", std::to_string(choice));
                            });
                        }});
        return rows;
    }
};

// ---------------------------------------------------------------- sys-con

class UsbPage : public ListPage {
    std::string Title() const override { return Tr(Text::Usb); }
    std::vector<Row> Build() override {
        Ini ini;
        if (!ini.Load(paths::UsbConfig))
            return {{.kind = Row::Kind::Note, .title = Tr(Text::UsbConfigMissing), .accent = Amber}};
        const bool rumble = Lower(ini.Get("global", "mode", "hiddbg")) == "mitm";
        const bool nintendo = ini.Get("global", "discovery_exclude_vidpid", "").empty();
        std::vector<Row> rows;
        rows.push_back({.title = Tr(Text::RemapButtons), .help = Tr(Text::RemapHelp), .activate = [] { app::Open(pages::RemapPads()); }});
        rows.push_back({.kind = Row::Kind::Toggle, .title = Tr(Text::UsbRumble), .help = Tr(Text::UsbRumbleHelp), .on = rumble,
                        .activate = [=] { SaveOption(paths::UsbConfig, "global", "mode", rumble ? "hiddbg" : "mitm"); }});
        rows.push_back({.kind = Row::Kind::Toggle, .title = Tr(Text::UsbNintendo), .help = Tr(Text::UsbNintendoHelp), .on = nintendo,
                        .activate = [=] { SaveOption(paths::UsbConfig, "global", "discovery_exclude_vidpid", nintendo ? "057e-*" : ""); }});
        return rows;
    }
};

} // namespace

std::unique_ptr<Page> pages::BluetoothSettings() { return std::make_unique<BluetoothPage>(); }
std::unique_ptr<Page> pages::UsbSettings() { return std::make_unique<UsbPage>(); }
