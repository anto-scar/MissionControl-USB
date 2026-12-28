// In-game overlay: battery of every controller and the most useful options, without leaving the game.
#define TESLA_INIT_IMPL
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#include <tesla.hpp>
#pragma GCC diagnostic pop

#include <vector>

#include "../../app/source/core/ini.hpp"
#include "../../app/source/core/live_switch.hpp"
#include "../../app/source/core/pads_switch.hpp"
#include "../../app/source/core/strings.hpp"

namespace {

// libtesla keeps the SD card closed: every access opens it for a moment
template <typename Action>
void WithSdCard(Action action) {
    tsl::hlp::doWithSDCardHandle(action);
}

std::vector<platform::Pad> ReadPads() {
    std::vector<platform::Pad> result;
    for (int slot = 0; slot < pads::SlotCount; slot++) {
        HidNpadStyleTag style;
        if (pads::Style(hidGetNpadStyleSet(pads::Ids[slot]), &style))
            result.push_back(pads::Describe(slot, style));
    }
    return result;
}

const char *LinkName(platform::PadLink link) {
    switch (link) {
        case platform::PadLink::Bluetooth: return "BT";
        case platform::PadLink::Usb: return "USB";
        case platform::PadLink::Rails: return Tr(Text::Rails);
        default: return "";
    }
}

class MainGui : public tsl::Gui {
public:
    tsl::elm::Element *createUI() override {
        auto *frame = new tsl::elm::OverlayFrame("JoyNexus", APP_VERSION);
        auto *list = new tsl::elm::List();

        list->addItem(new tsl::elm::CategoryHeader(Tr(Text::Connected)));
        m_pads = ReadPads();
        list->addItem(new tsl::elm::CustomDrawer([this](tsl::gfx::Renderer *renderer, s32 x, s32 y, s32 w, s32) { DrawPads(renderer, x, y, w); }), PadRows * PadRowHeight + 16);

        list->addItem(new tsl::elm::CategoryHeader(Tr(Text::ActiveNow)));
        WithSdCard([&] {
            for (const Module *module : {&BluetoothModule, &UsbModule}) {
                bool paused = false;
                if (live::GetModulePaused(*module, &paused))
                    AddToggle(list, Tr(module->name), !paused, [module](bool on) {
                        bool ok = false;
                        WithSdCard([&] { ok = live::SetModulePaused(*module, !on); });
                        return ok;
                    });
            }
        });
        bool wired = false;
        if (R_SUCCEEDED(setsysGetUsbFullKeyEnableFlag(&wired)))
            AddToggle(list, Tr(Text::Wired), wired, [](bool on) { return R_SUCCEEDED(setsysSetUsbFullKeyEnableFlag(on)); });

        WithSdCard([&] {
            // An older Mission Control reads these only when the console starts
            list->addItem(new tsl::elm::CategoryHeader(Tr(live::ReloadBluetooth() ? Text::AfterReconnect : Text::AfterRestart)));
            AddIniToggle(list, std::string("Bluetooth: ") + Tr(Text::Rumble), paths::BluetoothConfig, "general", "enable_rumble", "true", "true", "false");
            AddIniToggle(list, std::string("Bluetooth: ") + Tr(Text::MotionControls), paths::BluetoothConfig, "general", "enable_motion", "true", "true", "false");

            list->addItem(new tsl::elm::CategoryHeader(Tr(Text::AfterRestart)));
            if (files::Exists(paths::UsbConfig))
                AddIniToggle(list, std::string("USB: ") + Tr(Text::Rumble), paths::UsbConfig, "global", "mode", "hiddbg", "mitm", "hiddbg");
            list->addItem(new tsl::elm::CategoryHeader(Tr(Text::StartsWithConsole)));
            for (const Module *module : {&BluetoothModule, &UsbModule})
                if (module->IsInstalled())
                    AddToggle(list, Tr(module->name), module->IsEnabled(), [module](bool on) {
                        bool ok = false;
                        WithSdCard([&] { ok = module->SetEnabled(on); });
                        return ok;
                    });
        });
        frame->setContent(list);
        return frame;
    }

    void update() override {
        if (++m_frames % 60 == 0)
            m_pads = ReadPads();
    }

private:
    static constexpr int PadRows = 5, PadRowHeight = 30;

    // The switch goes back when the change could not be saved
    template <typename Change>
    static void AddToggle(tsl::elm::List *list, const std::string &title, bool on, Change change) {
        auto *item = new tsl::elm::ToggleListItem(title, on, Tr(Text::On), Tr(Text::Off));
        item->setStateChangedListener([item, change](bool state) {
            if (!change(state))
                item->setState(!state);
        });
        list->addItem(item);
    }

    static void AddIniToggle(tsl::elm::List *list, const std::string &title, const char *path, const char *section, const char *key,
                             const char *fallback, const char *onValue, const char *offValue) {
        const bool on = Lower(GetIni(path, section, key, fallback)) == onValue;
        AddToggle(list, title, on, [=](bool state) {
            bool ok = false;
            WithSdCard([&] { ok = SetIni(path, section, key, state ? onValue : offValue); });
            if (ok && path == paths::BluetoothConfig)
                live::ReloadBluetooth();
            return ok;
        });
    }

    // Two columns, so that all eight players and handheld mode fit
    void DrawPads(tsl::gfx::Renderer *renderer, s32 x, s32 y, s32 width) {
        const auto text = tsl::gfx::Renderer::a(tsl::style::color::ColorText), dim = tsl::gfx::Renderer::a(tsl::style::color::ColorDescription);
        if (m_pads.empty()) {
            renderer->drawString(Tr(Text::NoControllers), false, x + 15, y + 30, 18, dim);
            return;
        }
        for (size_t i = 0; i < m_pads.size(); i++) {
            const platform::Pad &pad = m_pads[i];
            const s32 left = x + 15 + static_cast<s32>(i / PadRows) * width / 2, line = y + 28 + static_cast<s32>(i % PadRows) * PadRowHeight;
            const std::string name = pad.slot == 8 ? std::string(Tr(Text::Handheld)) : "P" + std::to_string(pad.slot + 1) + " " + LinkName(pad.link);
            const std::string battery = pad.battery < 0 ? "-" : std::to_string(pad.battery) + "%" + (pad.charging ? " +" : "");
            const bool low = pad.battery >= 0 && pad.battery <= 25 && !pad.charging;
            renderer->drawString(name.c_str(), false, left, line, 17, dim);
            renderer->drawString(battery.c_str(), false, left + 92, line, 18, low ? tsl::gfx::Renderer::a(tsl::Color(0xF, 0x6, 0x6, 0xF)) : text);
        }
    }

    std::vector<platform::Pad> m_pads;
    int m_frames = 0;
};

class ManagerOverlay : public tsl::Overlay {
public:
    void initServices() override {
        pmdmntInitialize();
        WithSdCard([] { LoadLanguage(); });
    }
    void exitServices() override { pmdmntExit(); }
    std::unique_ptr<tsl::Gui> loadInitialGui() override { return initially<MainGui>(); }
};

} // namespace

int main(int argc, char **argv) {
    files::SetRoot("sdmc:");
    return tsl::loop<ManagerOverlay>(argc, argv);
}
