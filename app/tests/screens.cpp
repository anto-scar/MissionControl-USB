// Runs the real interface with scripted buttons and saves pictures. Usage: screens <SD card folder> <output folder> <en|it>
#include <cstdio>

#include "../source/core/files.hpp"
#include "../source/core/update.hpp"
#include "../source/ui/app.hpp"
#include "platform_host.hpp"

using namespace platform;
static std::string g_output;

static void Step(uint32_t button = 0) {
    Input input;
    input.down = input.held = button;
    g_console.inputs.push_back(input);
    app::Frame();
}
static void Press(uint32_t button, int times = 1) {
    while (times--) {
        Step(button);
        Step();
    }
}
static void Touch(int x, int y) {
    Input input;
    input.touching = true;
    input.x = x;
    input.y = y;
    g_console.inputs.push_back(input);
    app::Frame();
    Step();
}
static void Shot(const std::string &name) {
    Step();
    SavePicture(g_output + "/" + name + ".ppm");
}

int g_failed = 0;
void Expect(bool ok, const char *what) {
    if (!ok) {
        printf("FAILED: %s\n", what);
        g_failed = 1;
    }
}

int main(int argc, char **argv) {
    if (argc < 4)
        return 2;
    files::SetRoot(argv[1]);
    g_output = argv[2];
    const uint8_t *font = nullptr;
    if (!LoadFont(&font) || !canvas::Init(font))
        return 1;
    g_console.pads = {{.slot = 0, .kind = PadKind::Pro, .link = PadLink::Bluetooth, .battery = 75, .rightX = 0.08f},
                      {.slot = 1, .kind = PadKind::Pro, .link = PadLink::Usb}, {.slot = 2, .kind = PadKind::JoyConPair, .link = PadLink::Bluetooth, .battery = 25}};
    g_console.motion[0] = {true, {0.1f, -0.2f, -0.98f}, {0.4f, -0.1f, 0.02f}};
    app::Start();
    SaveLanguage(std::string(argv[3]) == "it" ? Language::Italian : Language::English);

    Shot("1-status");
    Press(A);
    Press(Down);
    Press(A); // Pause sys-con
    Shot("1b-paused");
    Expect(g_console.paused[&UsbModule] && !g_console.paused[&BluetoothModule], "only sys-con is paused");
    Press(A);
    Expect(!g_console.paused[&UsbModule], "sys-con is active again");
    Press(B);
    Press(Down);
    Press(A);
    Shot("2-controllers");
    Press(B);
    Press(Down);
    Press(A);
    for (int i = 0; i < 70; i++)
        Step();
    for (const uint32_t button : {A, X, Up, ZL, L3}) {
        g_console.pads[0].buttons = button;
        Step();
    }
    g_console.pads[0].buttons = B | R;
    g_console.pads[0].leftX = 0.6f;
    g_console.pads[0].leftY = 0.5f;
    Shot("3-test");
    g_console.pads[0].buttons = Plus | Minus;
    Step();
    g_console.pads[0].buttons = 0;
    Step();
    Press(Down);
    Press(A);
    Press(Down, 3);
    Press(Right, 3);
    Shot("4-bluetooth");
    Expect(g_console.bluetoothReloads == 3, "every changed Bluetooth option is applied at once");
    Press(B);
    Press(Down);
    Press(A);
    Shot("5-usb");
    Press(A);
    Shot("5b-pads");
    Press(A);
    Press(A);
    Press(Down);
    Shot("5c-choose");
    Press(A);
    Shot("5d-remapped");
    Press(B);
    Shot("5e-unsaved");
    Press(B);     // Stay
    Press(Up, 20);
    Press(A);     // Save
    Shot("5f-saved");
    Press(B, 2);
    Press(Down);
    Press(A);
    Press(Down);
    Press(A);
    Shot("6-log");
    Press(B, 2);
    Press(Down);
    Press(A);
    Press(A);
    Press(Down);
    Press(A);
    Shot("7-backup");
    Press(B, 2);
    Touch(120, 88 + 58 * 7 + 20);
    g_console.web[update::LatestReleaseUrl] = R"({"tag_name":"v9.9.9","assets":[{"name":"MissionControl-USB-v9.9.9.zip","size":5,"digest":"sha256:00",)"
        R"("browser_download_url":"https://github.com/anto-scar/MissionControl-USB/releases/download/v9.9.9/MissionControl-USB-v9.9.9.zip"}]})";
    Press(Down);
    Press(A);
    Shot("8-update");
    Press(A);
    Shot("8b-no-network");
    Press(A);
    Touch(120, 88 + 58 * 8 + 20);
    Shot("9-settings");
    g_console.firmware = {24, 0, 0};
    Touch(120, 88 + 20);
    Shot("10-new-firmware");
    return g_failed;
}
