#pragma once

namespace paths {
constexpr const char *BluetoothConfig = "/config/MissionControl/missioncontrol.ini";
constexpr const char *BluetoothLog = "/config/MissionControl/log.txt";
constexpr const char *UsbConfig = "/config/sys-con/config.ini";
constexpr const char *UsbPause = "/config/sys-con/pause"; // sys-con lets go of every controller while it exists
constexpr const char *UsbLog = "/config/sys-con/log.txt";
constexpr const char *Data = "/config/controller-manager";
constexpr const char *Settings = "/config/controller-manager/settings.ini";
constexpr const char *Backups = "/config/controller-manager/backups";
constexpr const char *Remaps = "/config/controller-manager/remap";
constexpr const char *Reports = "/config/controller-manager/reports";
constexpr const char *Update = "/config/controller-manager/update";
constexpr const char *BluetoothModule = "/atmosphere/contents/010000000000bd00";
constexpr const char *UsbModule = "/atmosphere/contents/690000000000000D";
constexpr const char *OverlayLoader = "/atmosphere/contents/420000000007E51A";
constexpr const char *OverlayMenu = "/switch/.overlays/ovlmenu.ovl";
} // namespace paths
