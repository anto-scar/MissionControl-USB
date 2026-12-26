// Controller Manager: control app for Mission Control (Bluetooth) and sys-con (USB).
#include "core/files.hpp"
#include "core/platform.hpp"
#include "ui/app.hpp"

int main() {
    files::SetRoot("sdmc:");
    const uint8_t *font = nullptr;
    if (platform::Init() && platform::LoadFont(&font) && canvas::Init(font))
        app::Run();
    platform::Exit();
    return 0;
}
