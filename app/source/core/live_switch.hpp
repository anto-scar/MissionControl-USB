// Talks to the running modules, so that changes apply without a restart. Used by the app and by the overlay.
#pragma once
#include <switch.h>

#include "files.hpp"
#include "modules.hpp"

namespace live {

// Commands added to Mission Control's own service in mc_mitm/source/mc/mc_service.hpp
enum Command : u32 { ReloadConfiguration = 1000, SetPaused = 1001, GetPaused = 1002 };

// Runs the action with a session to Mission Control. False when it is not running
template <typename Action>
bool WithBluetooth(Action action) {
    if (R_FAILED(smInitialize()))
        return false;
    // sm makes the caller wait until a missing service appears, so ask first
    const SmServiceName name = smEncodeName("mc");
    u8 registered = 0;
    Service service;
    bool ok = R_SUCCEEDED(tipcDispatchInOut(smGetServiceSessionTipc(), 65100, name, registered)) && registered &&
              R_SUCCEEDED(smGetServiceWrapper(&service, name));
    if (ok) {
        ok = R_SUCCEEDED(action(&service));
        serviceClose(&service);
    }
    smExit();
    return ok;
}

inline bool ReloadBluetooth() {
    return WithBluetooth([](Service *service) { return serviceDispatch(service, Command::ReloadConfiguration); });
}

inline bool IsRunning(const Module &module) {
    u64 pid = 0;
    return R_SUCCEEDED(pmdmntGetProcessId(&pid, module.programId));
}

// False when the module is not running, or is a version that cannot be paused. For sys-con the SD card must be open
inline bool GetModulePaused(const Module &module, bool *paused) {
    if (&module == &UsbModule) {
        *paused = files::Exists(paths::UsbPause);
        return IsRunning(module);
    }
    u8 value = 0;
    const bool ok = WithBluetooth([&](Service *service) { return serviceDispatchOut(service, Command::GetPaused, value); });
    *paused = value != 0;
    return ok;
}

inline bool SetModulePaused(const Module &module, bool paused) {
    if (&module == &UsbModule) // Checked by sys-con twice a second
        return paused ? files::Write(paths::UsbPause, "") : !files::Exists(paths::UsbPause) || files::Remove(paths::UsbPause);
    const u8 value = paused;
    return WithBluetooth([&](Service *service) { return serviceDispatchIn(service, Command::SetPaused, value); });
}

} // namespace live
