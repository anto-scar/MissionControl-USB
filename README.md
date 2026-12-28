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

<sub>The pictures show the real app interface, drawn on a PC with sample data. They are not console captures.</sub>

**Contents:** [Requirements](#requirements) · [Installation](#installation) · [Using it](#using-it) · [Options](#options) · [Differences from the originals](#what-is-different-from-the-originals) · [Known limits](#known-limits) · [Troubleshooting](#troubleshooting) · [Building](#building-from-source) · [Credits and licenses](#credits-and-licenses)

> [!NOTE]
> v2.1.0 is tested and working on a real console; v2.1.1 only changes the address the app gets updates from, and was checked on a PC. This is an unofficial build and not every controller model has been tried, so back up your SD card first and keep the [recovery steps](#if-the-console-does-not-boot) at hand. Please report problems here, not to the original projects.

## Requirements

- A Switch that can run [Atmosphère](https://github.com/Atmosphere-NX/Atmosphere/releases). Other custom firmware is not supported.
- An Atmosphère release that supports your firmware. For firmware 23.6.0, Mission Control needs Atmosphère 1.12.3 or later.
- For wired controllers: the dock, or a USB-C OTG adapter.
- For updates from the app: an internet connection on the console.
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

### Step by step

**Pair a Bluetooth controller**
1. Open *Controllers > Pair or reorder controllers*. The console's own pairing screen opens.
2. Put the controller in pairing mode and wait for it to appear.
3. Open *Controller test* and press every button: tested buttons stay lit. Leave the sticks alone for a moment to measure drift, and click both sticks to try the rumble.

**Remap a wired controller**
1. Plug the controller in once, so that the app can list it.
2. Open *Wired (USB) > Remap buttons* and choose it. *Show all known models* lists the others.
3. Choose a button, then what it should do. *Restore the original buttons* undoes everything.
4. Choose *Save*, then unplug and reconnect the controller.

**Back up and restore the settings**
1. Open *Backups > Create a backup*.
2. To go back, choose a saved backup, then *Restore*, and restart the console.

**Update**
1. Open *Updates > Check for updates* and confirm.
2. Do not turn off the console during the installation. Restart it at the end.

**Remapping** swaps two buttons, so no function is ever lost. It only applies to controllers handled by sys-con; for Bluetooth controllers use the console's own button mapping in System Settings.

**Updates** come only from this repository's releases, not pre-releases. The app checks the download against the checksum published by GitHub, unpacks it completely before it touches the installed files, and puts the previous version back if something goes wrong.

**Reports** contain your firmware version, options and logs. The custom Bluetooth address is left out, but read the file before you post it.

### The overlay

It shows the battery of up to eight players and handheld mode, and has switches for:

- Mission Control and sys-con, on or off at once
- *Pro Controller Wired Communication*
- Bluetooth rumble and motion controls
- USB rumble
- Which modules start with the console

## Options

The app writes these files for you. You can also edit them on a PC.

**Bluetooth**, in `/config/MissionControl/missioncontrol.ini`. If the file is missing, the defaults apply.

| Option in the app | Key | Values | Default |
|---|---|---|---|
| Rumble | `[general] enable_rumble` | `true`, `false` | `true` |
| Motion controls | `[general] enable_motion` | `true`, `false` | `true` |
| Button combos for HOME and Capture | `[general] enable_button_combos` | `true`, `false` | `true` |
| Bluetooth log | `[general] enable_logging` | `true`, `false` | `true` |
| Trigger threshold | `[misc] analog_trigger_activation_threshold` | 0 to 100 (%) | 50 |
| DualSense light bar brightness | `[misc] dualsense_lightbar_brightness` | 0 (off) to 9 | 5 |
| DualSense player indicator lights | `[misc] dualsense_enable_player_leds` | `true`, `false` | `true` |
| DualSense rumble strength | `[misc] dualsense_vibration_intensity` | 1 (12.5%) to 8 (100%) | 4 |
| DualSense trigger travel limit | `[misc] dualsense_adaptive_trigger_travel` | 0 (off) to 100 (%) | 0 |
| DualShock 4 light bar brightness | `[misc] dualshock4_lightbar_brightness` | 0 (off) to 9 | 5 |
| DualShock 4 polling rate | `[misc] dualshock4_polling_rate` | 0 (fastest) to 16 (slowest) | 8 |
| DualShock 3 pairing with the USB cable | `[misc] dualshock3_enable_usb_pairing` | `true`, `false` | `true` |
| DualShock 3 player light pattern | `[misc] dualshock3_led_mode` | 0 Switch, 1 PS3, 2 hybrid | 0 |
| Not in the app | `[bluetooth] host_name`, `host_address` | Name and address of the console's Bluetooth adapter | Not set |

**Wired**, in the `[global]` section of `/config/sys-con/config.ini`. The comments in that file explain the other sys-con options.

| Option in the app | Key | Values | Default |
|---|---|---|---|
| USB controller rumble | `mode` | `hiddbg` off, `mitm` on | `hiddbg` |
| Let sys-con handle wired Switch pads | `discovery_exclude_vidpid` | Empty for on, `057e-*` for off | `057e-*` |

**Files made by the app**, in `/config/controller-manager`: `settings.ini` (language), `backups`, `remap` (the original buttons of remapped controllers) and `reports`. The folder and the `controller-manager` files keep their old name so that updates and settings still work.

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

### Common problems

| Problem | What to try |
|---|---|
| A wired Xbox pad does not appear | Wait about a minute in the dock |
| A wired pad connects but its buttons do nothing | Turn on *Wired (USB) > Let sys-con handle wired Switch pads*, then restart the console |
| A wired controller misbehaves after turning on rumble | Turn off *USB controller rumble*, then restart the console |
| A controller does not respond after turning a module on again | Unplug or disconnect it, then connect it again |
| The controller you were using stops working when you turn a module off | That module was handling it. Use the Joy-Con or the touch screen to turn it on again, or restart the console |
| The app says that the pairing screen could not be opened | Use *Controllers > Change Grip/Order* in the HOME Menu |
| The overlay does not appear | Install an [overlay loader and menu](#overlay-optional). *Settings* in the app tells you if they are missing |
| *Updates* cannot reach GitHub | Check the internet connection and the date of the console |
| *Updates* in v2.0.0 or v2.1.0 does not find newer versions | Install the latest release by hand once |
| The app reports that an interrupted update was undone | The previous version is back. Restart the console, then try again |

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

`python tools/make_logo.py` redraws the logo.

### PC tests

They cover settings, remapping, backups, the report, and installing the package in a temporary folder. You need make, g++ and zlib (on Windows, the UCRT64 environment of [MSYS2](https://www.msys2.org)), but not devkitPro. The installation test uses the release zip, which is not in the repository: download it to the root of the repository first.

```bash
gh release download v2.1.1 --repo anto-scar/JoyNexus --pattern "JoyNexus-v2.1.1.zip"
make -C app/tests
```

You can download the zip with a browser instead, or give the path of another one with `PACKAGE=<path>`, relative to `app/tests`.

## Credits and licenses

- **[ndeadly](https://github.com/ndeadly)** and contributors for Mission Control: GPL-2.0, see [`mc_mitm/LICENSE`](mc_mitm/LICENSE)
- **[o0Zz](https://github.com/o0Zz)**, cathery and contributors for sys-con: GPL-3.0, see [`sys-con/LICENSE`](sys-con/LICENSE)
- **[WerWolv](https://github.com/WerWolv)** for libtesla, used by the overlay: GPL-2.0 or later, see [`LICENSE`](overlay/third_party/libtesla/LICENSE)
- **[Sean Barrett](https://github.com/nothings)** for stb_truetype: MIT or public domain, see the end of [`stb_truetype.h`](third_party/stb/stb_truetype.h)
- **[Atmosphère-NX](https://github.com/Atmosphere-NX/Atmosphere-libs)** for Atmosphere-libs, used by Mission Control: GPL-2.0, same text as [`mc_mitm/LICENSE`](mc_mitm/LICENSE)
- **[o0Zz](https://github.com/o0Zz/HIDDataInterpreter)** for HIDDataInterpreter, used by sys-con: MIT, see [`HIDDataInterpreter-LICENSE.txt`](third_party/HIDDataInterpreter-LICENSE.txt)
- **[switchbrew](https://github.com/switchbrew/libnx)** for libnx, used by every part: ISC, see [`libnx-LICENSE.txt`](third_party/libnx-LICENSE.txt)
- **[devkitPro](https://devkitpro.org)** for the toolchain. Its C library is newlib: see [`newlib-LICENSE.txt`](third_party/newlib-LICENSE.txt)
- inih, used by both modules, and LZ4, part of Atmosphere-libs: BSD licenses, see [`inih-LICENSE.txt`](third_party/inih-LICENSE.txt) and [`lz4-LICENSE.txt`](third_party/lz4-LICENSE.txt)
- curl and zlib, used by the app: see [`curl-LICENSE.txt`](third_party/curl-LICENSE.txt) and [`zlib-LICENSE.txt`](third_party/zlib-LICENSE.txt)
- JoyNexus, app and overlay: GPL-3.0, see [`LICENSE`](LICENSE)

The [`LICENSE`](LICENSE) file in the root covers the app, the overlay and the tools, not the two modules or the third-party code. The modules are separate programs, each under its own license. They were modified in December 2026; the changes are listed above.

This project is not affiliated with Nintendo, Microsoft, Sony, or the original authors. Use it at your own risk.
