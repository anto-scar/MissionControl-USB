#include "pages.hpp"

#include "../core/files.hpp"
#include "../core/ini.hpp"
#include "../core/modules.hpp"
#include "../core/update.hpp"

using namespace theme;

namespace {

// ---------------------------------------------------------------- status

class StatusPage : public ListPage {
    std::string Title() const override { return Tr(Text::Status); }

    static void AddFirmwareNote(std::vector<Row> *rows) {
        const Version firmware = platform::FirmwareVersion(), atmosphere = platform::AtmosphereVersion();
        if (firmware > MaxFirmware) {
            rows->push_back({.kind = Row::Kind::Note, .title = Trf(Text::FirmwareTooNew, MaxFirmware.Text().c_str()), .accent = Amber});
        } else if (firmware >= MaxFirmware && atmosphere != Version{} && atmosphere < MinAtmosphereForMaxFirmware) {
            rows->push_back({.kind = Row::Kind::Note, .title = Trf(Text::AtmosphereTooOld, firmware.Text().c_str(), MinAtmosphereForMaxFirmware.Text().c_str()), .accent = Red});
        } else if (firmware != Version{}) {
            rows->push_back({.kind = Row::Kind::Note, .title = std::string(Tr(Text::FirmwareOk)) + ": " + firmware.Text() +
                             (atmosphere != Version{} ? std::string("  -  ") + Tr(Text::Atmosphere) + " " + atmosphere.Text() : ""), .accent = Green});
        }
    }

    // Turned on and off at once when the module can be paused, otherwise only its state
    static Row ModuleRow(const Module &module) {
        const bool installed = module.IsInstalled(), running = installed && platform::IsModuleRunning(module);
        bool paused = false;
        if (running && platform::GetModulePaused(module, &paused)) {
            Row row{.kind = Row::Kind::Toggle, .title = Tr(module.name), .help = Tr(&module == &UsbModule ? Text::UsbActiveHelp : Text::BluetoothActiveHelp), .on = !paused};
            row.activate = [&module, paused] {
                if (platform::SetModulePaused(module, !paused))
                    app::Toast(Tr(paused ? Text::ModuleOn : Text::ModuleOff), app::Tone::Good);
                else
                    app::Toast(Tr(Text::ModuleNoAnswer), app::Tone::Bad);
            };
            return row;
        }
        return {.kind = Row::Kind::Action, .title = Tr(module.name),
                .value = Tr(!installed ? Text::ModuleMissing : running ? Text::ModuleRunning : Text::ModuleStopped), .accent = running ? Green : installed ? Amber : Red};
    }

    static Row AutostartRow(const Module &module) {
        Row row{.kind = Row::Kind::Toggle, .title = Tr(module.name), .on = module.IsEnabled()};
        row.activate = [&module] {
            if (!module.SetEnabled(!module.IsEnabled()))
                return app::Toast(Tr(Text::SdError), app::Tone::Bad);
            app::NeedsReboot();
        };
        return row;
    }

    std::vector<Row> Build() override {
        std::vector<Row> rows;
        AddFirmwareNote(&rows);
        rows.push_back({.kind = Row::Kind::Header, .title = Tr(Text::ActiveNow)});
        for (const Module *module : {&BluetoothModule, &UsbModule})
            rows.push_back(ModuleRow(*module));
        rows.push_back({.kind = Row::Kind::Header, .title = Tr(Text::StartsWithConsole)});
        for (const Module *module : {&BluetoothModule, &UsbModule})
            if (module->IsInstalled())
                rows.push_back(AutostartRow(*module));
        rows.push_back({.kind = Row::Kind::Header, .title = Tr(Text::ConsoleOptions)});
        bool wired = false;
        if (platform::GetWired(&wired)) {
            Row row{.kind = Row::Kind::Toggle, .title = Tr(Text::Wired), .help = Tr(Text::WiredHelp), .on = wired};
            row.activate = [wired] {
                if (platform::SetWired(!wired))
                    app::Toast(Tr(Text::WiredChanged), app::Tone::Good);
                else
                    app::Toast(Tr(Text::WiredError), app::Tone::Bad);
            };
            rows.push_back(row);
        }
        return rows;
    }
};

// ---------------------------------------------------------------- controllers

class ControllersPage : public ListPage {
    std::string Title() const override { return Tr(Text::Controllers); }
    std::vector<Row> Build() override {
        std::vector<Row> rows;
        rows.push_back({.title = Tr(Text::Pair), .help = Tr(Text::PairHelp), .activate = [] {
                            if (!platform::ShowPairing())
                                app::Toast(Tr(Text::PairError), app::Tone::Bad);
                        }});
        rows.push_back({.kind = Row::Kind::Header, .title = Tr(Text::Connected)});
        const auto pads = platform::Pads();
        for (const platform::Pad &pad : pads) {
            const Color color = pad.battery < 0 ? Dim : pad.battery <= 25 && !pad.charging ? Red : pad.battery <= 50 ? Amber : Green;
            rows.push_back({.kind = Row::Kind::Value, .title = pages::SlotName(pad.slot) + "  -  " + pages::KindName(pad.kind),
                            .help = pages::LinkName(pad.link), .value = pages::BatteryText(pad), .accent = color});
        }
        if (pads.empty())
            rows.push_back({.kind = Row::Kind::Note, .title = Tr(Text::NoControllers), .accent = Faint});
        return rows;
    }
};

// ---------------------------------------------------------------- settings

class SettingsPage : public ListPage {
    std::string Title() const override { return Tr(Text::SettingsPage); }
    std::vector<Row> Build() override {
        const bool italian = GetLanguage() == Language::Italian;
        std::vector<Row> rows;
        rows.push_back({.kind = Row::Kind::Value, .title = Tr(Text::LanguageOption), .value = italian ? "Italiano" : "English", .activate = [italian] {
                            app::Pick(Tr(Text::LanguageOption), {"English", "Italiano"}, italian, [](int choice) {
                                if (!SaveLanguage(choice == 1 ? Language::Italian : Language::English))
                                    app::Toast(Tr(Text::SdError), app::Tone::Bad);
                            });
                        }});
        const bool overlay = files::Exists(paths::OverlayLoader) && files::Exists(paths::OverlayMenu);
        rows.push_back({.kind = Row::Kind::Header, .title = Tr(Text::OverlayTitle)});
        rows.push_back({.kind = Row::Kind::Note, .title = Tr(overlay ? Text::OverlayReady : Text::OverlayMissing), .accent = overlay ? Green : Amber});
        rows.push_back({.kind = Row::Kind::Header, .title = Tr(Text::About)});
        rows.push_back({.kind = Row::Kind::Note, .title = std::string("JoyNexus " APP_VERSION "\n") + Tr(Text::AboutText) + "\ngithub.com/anto-scar/MissionControl-USB", .accent = Teal});
        return rows;
    }
};

} // namespace

namespace pages {

Text Name(int index) {
    static constexpr Text Names[Count] = {Text::Status, Text::Controllers, Text::Test, Text::Bluetooth, Text::Usb,
                                          Text::Logs, Text::BackupsPage, Text::Updates, Text::SettingsPage};
    return Names[index];
}

std::unique_ptr<Page> Create(int index) {
    static constexpr std::unique_ptr<Page> (*Makers[Count])() = {Status, Controllers, ControllerTest, BluetoothSettings, UsbSettings,
                                                                 Logs, Backups, Updates, Settings};
    return Makers[index]();
}

void OnStart() {
    if (update::RecoverInterrupted()) {
        app::Tell(Tr(Text::UpdateRecovered));
        app::NeedsReboot();
    }
}

std::unique_ptr<Page> Status() { return std::make_unique<StatusPage>(); }
std::unique_ptr<Page> Controllers() { return std::make_unique<ControllersPage>(); }
std::unique_ptr<Page> Settings() { return std::make_unique<SettingsPage>(); }

std::string KindName(platform::PadKind kind) {
    switch (kind) {
        case platform::PadKind::Pro: return "Pro Controller";
        case platform::PadKind::Handheld: return Tr(Text::Handheld);
        case platform::PadKind::JoyConPair: return "Joy-Con (L+R)";
        case platform::PadKind::JoyConLeft: return "Joy-Con (L)";
        case platform::PadKind::JoyConRight: return "Joy-Con (R)";
        default: return Tr(Text::OtherController);
    }
}

std::string LinkName(platform::PadLink link) {
    switch (link) {
        case platform::PadLink::Bluetooth: return "Bluetooth";
        case platform::PadLink::Rails: return Tr(Text::Rails);
        case platform::PadLink::Usb: return "USB";
        default: return Tr(Text::Unknown);
    }
}

std::string SlotName(int slot) { return slot == 8 ? std::string(Tr(Text::Handheld)) : Trf(Text::Player, slot + 1); }

std::string BatteryText(const platform::Pad &pad) {
    if (pad.battery < 0)
        return Tr(Text::BatteryUnknown);
    return Trf(Text::Battery, pad.battery) + (pad.charging ? std::string(" (") + Tr(Text::Charging) + ")" : "");
}

} // namespace pages
