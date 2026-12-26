# MissionControl-USB

One SD card package that brings **Bluetooth and wired controllers** to a Nintendo Switch running Atmosphère. It combines modified versions of two existing projects with a small app to manage both:

| Part | What it does | Based on |
|---|---|---|
| **Mission Control** (background module) | Bluetooth controllers | [ndeadly/MissionControl](https://github.com/ndeadly/MissionControl) |
| **sys-con** (background module) | Wired USB controllers | [o0Zz/sys-con](https://github.com/o0Zz/sys-con) |
| **Controller Manager** (`.nro` app) | Pairing, button test, logs, options, turning modules on and off | Written for this package |

> [!WARNING]
> This is an early, unofficial build. It compiles and the USB module passes its unit tests, but **it has not been confirmed on a real console yet**. Back up your SD card first and keep the [recovery steps](#if-the-console-does-not-boot) at hand. Please report problems here, not to the original projects.

## Requirements

- A Switch that can run [Atmosphère](https://github.com/Atmosphere-NX/Atmosphere/releases). Other custom firmware is not supported.
- An Atmosphère release that supports your firmware. For firmware 23.6.0, Mission Control needs Atmosphère 1.12.3 or later.
- The Bluetooth patches cover firmware versions up to 23.6.0. After a system update, wait for a new release before booting with this package.

## Installation

1. Back up the `atmosphere` and `config` folders of your SD card.
2. Download `MissionControl-USB-v1.0.0.zip` from the [latest release](https://github.com/anto-scar/MissionControl-USB/releases/latest).
3. Extract it to the **root of the SD card**. Merge the folders and overwrite files when asked.
4. Restart the console.
5. Open **Controller Manager** from the Homebrew Menu.

If you already use Mission Control or sys-con, this package replaces them. It also overwrites `/config/sys-con/config.ini`, so save your copy if you customised it. Your `/config/MissionControl/missioncontrol.ini` is not touched.

## Using it

**Bluetooth:** choose *Pair or reorder controllers* in the app (or *Controllers > Change Grip/Order* in the HOME Menu), then put the controller in pairing mode.

**Wired:** plug the controller into the dock, or into the console with a USB-C OTG adapter. Xbox pads can take about a minute to appear in the dock.

### App options

| Option | Effect |
|---|---|
| Test controllers | Shows the buttons and sticks of every connected controller live. Hold **+** and **-** together to go back |
| Read the Bluetooth log / Read the USB log | Shows the module logs on screen |
| Pro Controller Wired Communication | Same as the setting in System Settings |
| Wired Switch pads handled by sys-con | OFF: the console handles devices with a Nintendo USB ID. ON: sys-con does. Try it if a wired Switch pad connects but its buttons do nothing |
| USB controller rumble | Turns on rumble for wired pads. Off by default for compatibility |
| Bluetooth log | Turns the Mission Control log on or off |
| Modules | Chooses whether each module starts with the console |

Restart the console when the app asks for it.

USB buttons can be remapped in `/config/sys-con/config.ini`. Bluetooth settings go in `/config/MissionControl/missioncontrol.ini`: copy the `.template` file next to it to start.

## What is different from the originals

**Mission Control**

- Controllers that are not in the built-in list are asked whether they speak the Switch protocol. If they answer, they are handled as a Pro Controller.
- Buttons and sticks of the simple Switch report (`0x3F`) are decoded correctly. Before, buttons were ignored and sticks had the wrong scale.
- A diagnostic log is written to `/config/MissionControl/log.txt` and recreated on every boot. Turn it off with `enable_logging=false`.
- A USB error while pairing a DualShock 3 is logged instead of crashing the console.

**sys-con**

- Xbox One pads that stay silent get other start-up sequences, one every 3 seconds, until a button press arrives (up to 16 attempts).
- Xbox One pads without a start-up sequence of their own also get two packets that many third-party models need.
- If the ID of a pad says Xbox 360 but its USB interface is Xbox One, or the other way round, the interface wins.
- It starts in `hiddbg` mode, the most compatible one. Rumble needs `mitm` mode, which the app can turn on.

## Known limits

- Bluetooth LE controllers are not supported wirelessly. This includes Xbox Series pads and Xbox One pads with firmware 5.x. They may work wired.
- Controllers with their own proprietary protocol need specific support.
- The app cannot remap USB buttons yet.

## Troubleshooting

### If the console does not boot

Turn it off, open the SD card on a PC (or use USB mode in Hekate), and:

1. Delete `/atmosphere/contents/690000000000000D` (the USB module) and try again.
2. If that is not enough, also delete `/atmosphere/contents/010000000000bd00` (the Bluetooth module) and these folders in `/atmosphere/exefs_patches`: `bluetooth_patches`, `btm_patches`, `hid_patches`.
3. Restore your backup.

### Reporting a controller that does not work

[Open an issue](https://github.com/anto-scar/MissionControl-USB/issues) with the controller model, how it was connected, your firmware and Atmosphère versions, and these logs:

- `/config/MissionControl/log.txt` (copy it before restarting, because it is recreated on every boot)
- `/config/sys-con/log.txt`

## Building from source

`mc_mitm` and `sys-con` contain only the files that were changed or added, at the same paths as in the original projects. Copy them over these exact commits:

| Folder | Original project | Commit |
|---|---|---|
| `mc_mitm` | ndeadly/MissionControl | [`ae377e6`](https://github.com/ndeadly/MissionControl/tree/ae377e662e4801b4c363a3fd696f23f7958c8ff1) |
| `sys-con` | o0Zz/sys-con | [`9d17be1`](https://github.com/o0Zz/sys-con/tree/9d17be1d472bc7038b63ceb5b92e84ece4b11f58) |

Install [devkitPro](https://devkitpro.org/wiki/Getting_Started) with the `switch-dev` group, then run from this repository:

```bash
# App
make -C app

# Bluetooth module
git clone https://github.com/ndeadly/MissionControl.git build-mc
git -C build-mc checkout ae377e662e4801b4c363a3fd696f23f7958c8ff1
git -C build-mc submodule update --init --recursive
cp -r mc_mitm build-mc/
make -C build-mc dist

# USB module
git clone https://github.com/o0Zz/sys-con.git build-sys-con
git -C build-sys-con checkout 9d17be1d472bc7038b63ceb5b92e84ece4b11f58
git -C build-sys-con submodule update --init --recursive
cp -r sys-con/. build-sys-con/
make -C build-sys-con dist
```

The release zip holds the output of the two modules plus `app/controller-manager.nro` in `/switch`. The `sys-con.nro` companion app is left out.

## Credits and licenses

- **[ndeadly](https://github.com/ndeadly)** and contributors for Mission Control: GPL-2.0, see [`mc_mitm/LICENSE`](mc_mitm/LICENSE)
- **[o0Zz](https://github.com/o0Zz)**, cathery and contributors for sys-con: GPL-3.0, see [`sys-con/LICENSE`](sys-con/LICENSE)
- Controller Manager: GPL-3.0, see [`app/LICENSE`](app/LICENSE)

The two modules are separate programs, each under its own license. They were modified in December 2026; the changes are listed above.

This project is not affiliated with Nintendo, Microsoft, Sony, or the original authors. Use it at your own risk.
