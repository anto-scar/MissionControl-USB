<img src="assets/logo.png" width="128" align="right" alt="JoyNexus logo">

# JoyNexus

One SD card package that brings **Bluetooth and wired controllers** to a Nintendo Switch running Atmosphère. It combines modified versions of two existing projects with an app and an in-game overlay to manage both:

| Part | What it does | Based on |
|---|---|---|
| **Mission Control** (background module) | Bluetooth controllers | [ndeadly/MissionControl](https://github.com/ndeadly/MissionControl) |
| **sys-con** (background module) | Wired USB controllers | [o0Zz/sys-con](https://github.com/o0Zz/sys-con) |
| **JoyNexus** (`.nro` app) | Pairing, controller test, button remapping, options, backups, updates | Written for this package |
| **JoyNexus** (`.ovl` overlay, optional) | Battery levels and main options without leaving the game | Written for this package, with [libtesla](https://github.com/WerWolv/libtesla) |

![Controller test](assets/test.png)

| Status | Button remapping |
|---|---|
| ![Status](assets/status.png) | ![Button remapping](assets/remap.png) |

> [!NOTE]
> v2.1.0 is tested and working on a real console; v2.1.1 only changes the address the app gets updates from, and was checked on a PC. This is an unofficial build and not every controller model has been tried, so back up your SD card first and keep the [recovery steps](#if-the-console-does-not-boot) at hand. Please report problems here, not to the original projects.

## Requirements

- A Switch that can run [Atmosphère](https://github.com/Atmosphere-NX/Atmosphere/releases). Other custom firmware is not supported.
- An Atmosphère release that supports your firmware. For firmware 23.6.0, Mission Control needs Atmosphère 1.12.3 or later.
- The Bluetooth patches cover firmware versions up to 23.6.0. After a system update, wait for a new release before booting with this package.

## Installation

1. Back up the `atmosphere` and `config` folders of your SD card.
2. Download `JoyNexus-v2.1.1.zip` from the [latest release](https://github.com/anto-scar/JoyNexus/releases/latest).
3. Extract it to the **root of the SD card**. Merge the folders and overwrite files when asked.
4. Restart the console.
5. Open **JoyNexus** from the Homebrew Menu.

If you already use Mission Control or sys-con, this package replaces them. Extracting it also overwrites `/config/sys-con/config.ini`, which holds the options and button remaps of wired controllers: skip that file if you want to keep yours. Your `/config/MissionControl/missioncontrol.ini` is not touched.

The app can install new versions by itself (*Updates*) and keeps all your settings. This repository used to be called MissionControl-USB, and v2.0.0 and v2.1.0 only accept updates from that name: from those versions, install v2.1.1 or later by hand once, as above.

### Overlay (optional)

The overlay needs an overlay loader and menu, which are not included. [Ultrahand Overlay](https://github.com/ppkantorski/Ultrahand-Overlay#installation) has both. Then open its menu during a game and choose **JoyNexus**.

## Using it

**Bluetooth:** choose *Pair or reorder controllers* in the app (or *Controllers > Change Grip/Order* in the HOME Menu), then put the controller in pairing mode.

**Wired:** plug the controller into the dock, or into the console with a USB-C OTG adapter. Xbox pads can take about a minute to appear in the dock.

### The app

It works with buttons and touch. The language is English by default; Italian is in *Settings*.

| Page | What you can do |
|---|---|
| Status | See if your firmware is supported, turn Bluetooth and USB support on and off at once, choose which modules start with the console, change *Pro Controller Wired Communication* |
| Controllers | Pair controllers, see how they are connected and their battery level |
| Controller test | Check buttons, sticks, stick drift, motion and rumble. Hold **+** and **-** to go back |
| Bluetooth | Rumble, motion, trigger threshold, light bar brightness and the other Mission Control options |
| Wired (USB) | Remap buttons for each controller model, turn on rumble, let sys-con handle wired Switch pads |
| Logs and report | Read the logs, or save everything in one file to attach to an issue |
| Backups | Save and restore the settings of both modules, the remaps and the app |
| Updates | Download and install new releases from GitHub |

**What needs a restart**, in the app and in the overlay:

| Change | Applies |
|---|---|
| Mission Control on or off | At once. Off disconnects controllers not made for the Switch and keeps them away; Nintendo controllers keep working |
| sys-con on or off | At once. Off lets go of all wired controllers. If one does not respond after turning it on again, reconnect it |
| *Pro Controller Wired Communication*, button remaps, Bluetooth options | After reconnecting the controller |
| USB rumble, wired Switch pads, which modules start with the console, updates | After restarting the console |

Turning a module off this way only lasts until the console restarts, and the module keeps its memory in the meantime.

**Remapping** swaps two buttons, so no function is ever lost. It only applies to controllers handled by sys-con; for Bluetooth controllers use the console's own button mapping in System Settings.

**Updates** come only from this repository's releases, not pre-releases. The app checks the download against the checksum published by GitHub, unpacks it completely before it touches the installed files, and puts the previous version back if something goes wrong.

**Reports** contain your firmware version, options and logs. The custom Bluetooth address is left out, but read the file before you post it.

## What is different from the originals

**Mission Control**

- Controllers that are not in the built-in list are asked whether they speak the Switch protocol. If they answer, they are handled as a Pro Controller.
- Buttons and sticks of the simple Switch report (`0x3F`) are decoded correctly. Before, buttons were ignored and sticks had the wrong scale.
- A diagnostic log is written to `/config/MissionControl/log.txt` and recreated on every boot. Turn it off with `enable_logging=false`.
- A USB error while pairing a DualShock 3 is logged instead of crashing the console.
- Its `mc` service has three more commands: read the options again (1000), pause (1001) and tell if it is paused (1002).

**sys-con**

- Xbox One pads that stay silent get other start-up sequences, one every 3 seconds, until a button press arrives (up to 16 attempts).
- Xbox One pads without a start-up sequence of their own also get two packets that many third-party models need.
- If the ID of a pad says Xbox 360 but its USB interface is Xbox One, or the other way round, the interface wins.
- It starts in `hiddbg` mode, the most compatible one. Rumble needs `mitm` mode, which the app can turn on.
- It lets go of all controllers while the file `/config/sys-con/pause` exists. The file is deleted when the console starts.

## Known limits

- Bluetooth LE controllers are not supported wirelessly. This includes Xbox Series pads and Xbox One pads with firmware 5.x. They may work wired.
- Controllers with their own proprietary protocol need specific support.
- Remapping covers buttons, not stick directions.
- Battery levels are approximate: the console reports them in steps of 25%.

## Troubleshooting

### If the console does not boot

Turn it off, open the SD card on a PC (or use USB mode in Hekate), and:

1. Delete `/atmosphere/contents/690000000000000D` (the USB module) and try again.
2. If that is not enough, also delete `/atmosphere/contents/010000000000bd00` (the Bluetooth module) and these folders in `/atmosphere/exefs_patches`: `bluetooth_patches`, `btm_patches`, `hid_patches`.
3. Restore your backup.

### Reporting a controller that does not work

[Open an issue](https://github.com/anto-scar/JoyNexus/issues) with the controller model, how it was connected, and the file made by *Logs and report > Export a report* (saved in `/config/controller-manager/reports`). Export it before restarting the console, because the Bluetooth log is recreated on every boot.

## Building from source

`mc_mitm` and `sys-con` contain only the files that were changed or added, at the same paths as in the original projects. Copy them over these exact commits:

| Folder | Original project | Commit |
|---|---|---|
| `mc_mitm` | ndeadly/MissionControl | [`ae377e6`](https://github.com/ndeadly/MissionControl/tree/ae377e662e4801b4c363a3fd696f23f7958c8ff1) |
| `sys-con` | o0Zz/sys-con | [`9d17be1`](https://github.com/o0Zz/sys-con/tree/9d17be1d472bc7038b63ceb5b92e84ece4b11f58) |

Install [devkitPro](https://devkitpro.org/wiki/Getting_Started) with the `switch-dev` group and the `switch-curl`, `switch-zlib` and `switch-libjpeg-turbo` packages. Mission Control also needs the libnx version in its `lib/libnx` submodule if yours is older. Then run from this repository:

```bash
# App and overlay
make -C app
make -C overlay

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

`python tools/make_package.py <modules>` puts everything in one zip. `<modules>` is an earlier release zip, or a folder with the output of both `make dist` merged together. The `sys-con.nro` companion app is left out.

`make -C app/tests` runs the PC tests: settings, remapping, backups, report, and installing the package in a temporary folder. It needs g++ and zlib. `python tools/make_logo.py` redraws the logo.

## Credits and licenses

- **[ndeadly](https://github.com/ndeadly)** and contributors for Mission Control: GPL-2.0, see [`mc_mitm/LICENSE`](mc_mitm/LICENSE)
- **[o0Zz](https://github.com/o0Zz)**, cathery and contributors for sys-con: GPL-3.0, see [`sys-con/LICENSE`](sys-con/LICENSE)
- **[WerWolv](https://github.com/WerWolv)** for libtesla, used by the overlay: GPL-2.0 or later, see [`LICENSE`](overlay/third_party/libtesla/LICENSE)
- **[Sean Barrett](https://github.com/nothings)** for stb_truetype: MIT or public domain, see the end of [`stb_truetype.h`](third_party/stb/stb_truetype.h)
- curl and zlib, used by the app: see [`curl-LICENSE.txt`](third_party/curl-LICENSE.txt) and [`zlib-LICENSE.txt`](third_party/zlib-LICENSE.txt)
- JoyNexus, app and overlay: GPL-3.0, see [`app/LICENSE`](app/LICENSE)

The two modules are separate programs, each under its own license. They were modified in December 2026; the changes are listed above.

This project is not affiliated with Nintendo, Microsoft, Sony, or the original authors. Use it at your own risk.
