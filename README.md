# OpenRGB + ELK-BLEDOM

[![BLEDOM build](https://github.com/wolkowyski/OpenRGB_Custom/actions/workflows/bledom.yml/badge.svg)](https://github.com/wolkowyski/OpenRGB_Custom/actions/workflows/bledom.yml)
[![Release](https://img.shields.io/github/v/release/wolkowyski/OpenRGB_Custom?label=release)](https://github.com/wolkowyski/OpenRGB_Custom/releases/latest)
[![License: GPL v2](https://img.shields.io/badge/license-GPL--2.0-blue)](LICENSE)

> [!NOTE]
> **This is a fork of [OpenRGB](https://gitlab.com/CalcProgrammer1/OpenRGB)** by Braian Wolkowyski. It adds
> support for **ELK-BLEDOM Bluetooth LE LED strips**, the generic strips sold as *Lambo Tech* and under many other brands.
> It is not affiliated with the OpenRGB project. The original OpenRGB README follows [further down](#openrgb).

**[⬇ Download the Windows build](https://github.com/wolkowyski/OpenRGB_Custom/releases/latest)**: unzip it and run `OpenRGB.exe`. No install is needed.

![The BLEDOM strip in OpenRGB, with its built-in effects](Documentation/Images/BLEDOM_Screenshot.png)

- A native Bluetooth LE driver on Windows that uses the WinRT GATT API and needs no extra dependencies.
- Strips are added by **name + MAC** in *Settings → Manually Added Devices*. You can add as many as you want.
- Modes: **Direct** (any color, for PC-driven effects), every built-in effect of the strip (**Breathing**, **Flashing**, **Jump**, **Cross Fade**) with speed control, and a real **Off**.
- The strip connects in the background and reconnects automatically. Writes are rate-limited so PC effects don't flood the strip.
- Tested on a real strip: color, brightness, power off and on, every built-in effect and the settings screen.

| Mode | What it does | Options |
|---|---|---|
| Direct | Any color, updated live | Brightness |
| Breathing | Fades in and out | One of 7 colors, or cycling through them · Speed |
| Flashing | Strobe | One of 7 colors, or cycling through them · Speed |
| Jump (7 Colors) | Jumps between 7 colors | Speed |
| Jump (RGB) | Jumps between red, green and blue | Speed |
| Cross Fade (pick 2 colors) | Fades smoothly between two colors | *Mode-Specific*: pick Color 1 and Color 2 in the LED list (they snap to red, green or blue). *Random*: cycles through all three · Speed |
| Off | Powers the strip off | |

Built-in effects run on the strip itself. Their colors snap to the ones the firmware supports, and some firmwares (including the one tested) ignore the brightness slider while an effect runs. For anything else, such as smooth rainbows, music or syncing with other devices, use Direct with the [OpenRGB Effects Plugin](https://gitlab.com/OpenRGBDevelopers/OpenRGBEffectsPlugin).

## Setup

1. Find the strip's MAC address, for example with *nRF Connect* on your phone.
2. Close the strip's phone app. The strip only accepts one Bluetooth connection at a time.
3. In OpenRGB, go to *Settings → Manually Added Devices → Add → ELK-BLEDOM (Bluetooth LE)*, enter a name and the MAC, then save and rescan.

## How it works

```mermaid
flowchart LR
    UI["OpenRGB GUI / CLI / SDK"] --> RC["RGBController_BLEDOM<br/>modes → effect codes"]
    RC --> C["BLEDOMController<br/>keeps only the latest request"]
    C -->|worker thread| W["WinRT GATT<br/>write without response"]
    W -->|"9-byte frames on FFF3 / FFE9"| S(("ELK-BLEDOM strip"))
    P["BLEDOMProtocol.h<br/>frames, MAC, color mapping"] -.-> RC
    P -.-> C
```

- [`BLEDOMProtocol.h`](Controllers/BLEDOMController/BLEDOMProtocol.h) documents the protocol, which was captured from a real strip. It holds the pure parts: frame builders, MAC parsing, and how a color snaps to one of the firmware's presets.
- [`BLEDOMController_Windows.cpp`](Controllers/BLEDOMController/BLEDOMController_Windows.cpp) handles the connection. Calls never block. A worker thread sends only the most recent state, in the order the strip needs it (power, effect, speed, brightness, color). It retries every 5 s if the strip is out of range or busy.
- [`RGBController_BLEDOM_Windows.cpp`](Controllers/BLEDOMController/RGBController_BLEDOM_Windows.cpp) maps OpenRGB modes to the strip's effects. The settings page is in [`qt/ManualDevicesSettingsPage/BLEDOMSettingsEntry/`](qt/ManualDevicesSettingsPage/BLEDOMSettingsEntry/).

## Also fixed in this fork

- **EVGA RTX 30 (Ampere) cards:** current OpenRGB resets the GPU's ARGB header to 1 LED every time it loads the saved zone configuration, so only the first LED of the fans plugged into the card lights up. Here the *Addressable Header* zone can be resized (1–60 LEDs) and starts from the count stored on the card. If yours is already stuck at 1 LED, open *Edit Device* on that zone, set the real LED count and press *Save To Device*. The code is in [`RGBController_EVGAGPUv3.cpp`](Controllers/EVGAAmpereGPUController/RGBController_EVGAGPUv3.cpp).
- **GUI freezes with slow devices:** with SMBus RAM such as Kingston Fury DDR5, every color change in the GUI waited for the device to finish writing (about 0.4 s). Changes are now handed to the device thread without waiting, so the window stays responsive. The code is in [`RGBController.cpp`](RGBController/RGBController.cpp).

## Tests and CI

- [`tests/bledom`](tests/bledom/test_bledom_protocol.cpp) holds unit tests for the protocol: every frame, MAC parsing, and the color-to-preset and cross-fade mapping. They need no Qt or Bluetooth.
- [`.github/workflows/bledom.yml`](.github/workflows/bledom.yml) runs those tests and builds the full Windows x64 app on every push. Pushing a `bledom-v*` tag attaches the zip and its `SHA256SUMS.txt` to a draft release.

## Build (Windows)

You need Qt 6 (MSVC 2022 64-bit) and Visual Studio Build Tools with the Windows 11 SDK. From an *x64 Native Tools* prompt with Qt's `bin` folder in `PATH`:

```bat
qmake OpenRGB.pro CONFIG-=debug_and_release CONFIG+=release
jom
powershell -File scripts\package-bledom-windows.ps1
```

`nmake` works instead of `jom`, only slower. The script leaves the portable zip in `dist\`. To run only the protocol tests with any C++17 compiler:

```sh
g++ -std=c++17 -I Controllers/BLEDOMController tests/bledom/test_bledom_protocol.cpp -o test_bledom && ./test_bledom
```

## Limitations

- **Windows only.** The driver uses WinRT, so there is no BLEDOM support in Linux or macOS builds. The rest of OpenRGB is unchanged there.
- **One connection per strip.** While OpenRGB is connected, the phone app can't connect, and the other way around.
- **No state read-back.** The strip doesn't report its color or mode, so OpenRGB shows what it last sent. Changes made from the strip's own remote or phone app aren't reflected.
- **Tested on one strip.** The FFE9 write characteristic that some variants use is supported but untested. Some firmwares ignore brightness while an effect runs.
- **Based on OpenRGB master from 19 Nov 2026.** Upstream changes after that date are not merged in yet.

---

<a id="openrgb"></a>

## ![OpenRGB](Documentation/Images/OpenRGB.png "OpenRGB Logo")

![Pipeline Status](https://gitlab.com/CalcProgrammer1/OpenRGB/badges/master/pipeline.svg)

One of the biggest complaints about RGB is the software ecosystem surrounding it.  Every manufacturer has their own app, their own brand, their own style.  If you want to mix and match devices, you end up with a ton of conflicting, functionally identical apps competing for your background resources.  On top of that, these apps are proprietary and Windows-only.  Some even require online accounts.  What if there was a way to control all of your RGB devices from a single app, on Windows, Linux, and MacOS, without any nonsense?  That is what OpenRGB sets out to achieve.  One app to rule them all.

## Features

* Set colors and select effect modes for a wide variety of RGB hardware
* Save and load profiles
* Control lighting from third party software using the OpenRGB SDK
* Command line interface
* Connect multiple instances of OpenRGB to synchronize lighting across multiple PCs
* Can operate standalone or in a client/headless server configuration
* View device information
* No official/manufacturer software required
* Graphical view of device LEDs makes creating custom patterns easy

![OpenRGB_Device_View](Documentation/Images/OpenRGB_Screenshot.png "OpenRGB Device View Screenshot")

## Website

* Check out our website at [openrgb.org](https://openrgb.org)

## Supported Devices

* See the [Supported Devices](https://openrgb.org/devices.html) page for the current list of supported devices.

## WARNING!

This project interacts directly with hardware using reverse engineered protocols.  While we do our best to make sure we're sending the right data, there is always some risk in sending data to hardware when we don't understand exactly how that hardware works.  There have been issues in the past with certain hardware getting damaged/bricked and we have either disabled or fixed the offending code.  That said, with OpenRGB always changing and the landscape of RGB devices being of widely varying quality, we can't guarantee it won't happen again.  By installing and using OpenRGB you accept this risk.

## Download OpenRGB

  * Pre-built binaries are available for the following platforms:
    * Windows
    * Linux (AppImage, .deb, and .rpm)
    * MacOS
  * Released versions are available to download on [OpenRGB.org](https://openrgb.org/releases.html) or under [Releases](https://gitlab.com/CalcProgrammer1/OpenRGB/-/releases/permalink/latest).
  * Experimental (aka Pipeline) versions are available to download on [OpenRGB.org](https://openrgb.org/index.html#pl).
  * On Windows, you will need the **Microsoft Visual 2019 C++ runtime** installed.  You can get it [here](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist?view=msvc-170#latest-supported-redistributable-version).
  * An official Flatpak release is [available on Flathub](https://flathub.org/apps/details/org.openrgb.OpenRGB)
    * Note: If using the AppImage or Flatpak versions, ensure you [install the latest udev rules](Documentation/UdevRules.md).
  * Released versions are officially packaged for various distributions including Alpine, Fedora, and Arch.
  * Arch users can also install from the [Extra repository](https://archlinux.org/packages/extra/x86_64/openrgb/) or from the AUR for the [pipeline](https://aur.archlinux.org/packages/openrgb-git/) version.

## Compile OpenRGB

  * Instructions for compiling from source are [available here](Documentation/Compiling.md).

## Setup Device Access

  * After installing OpenRGB, please see the [SMBus Access](Documentation/SMBusAccess.md) and [USB Access](Documentation/USBAccess.md) pages for instructions on setting up access to your RGB devices.

## Join Our Discord

* https://discord.gg/AQwjJPY

## Follow Us On Mastodon

* https://floss.social/@OpenRGB

## Visit Our Lemmy Community

* https://lemmy.ml/c/OpenRGB

## How-Tos and FAQs

* [Windows Setup and Usage](https://gitlab.com/OpenRGBDevelopers/OpenRGB-Wiki/-/blob/stable/User-Documentation/OpenRGB-Windows-Setup-and-Usage.md)
* [Frequently Asked Questions](https://gitlab.com/OpenRGBDevelopers/OpenRGB-Wiki/-/blob/stable/User-Documentation/Frequently-Asked-Questions.md)

## Support OpenRGB

* OpenRGB is a project I created to solve a problem I had with the RGB ecosystem.  My goal isn't to make money off of this project.  That said, people have requested to donate, and donations allow me to buy more RGB stuff to reverse engineer.
* [Donate via PayPal](https://www.paypal.com/cgi-bin/webscr?cmd=_donations&business=4VPTFMD3G4QVG&item_name=OpenRGB+Development&currency_code=USD&source=url)
* [Become a Patron](https://www.patreon.com/CalcProgrammer1) (I'm not doing any Patreon-exclusive content, it's purely for donation)
* Donate via Bitcoin: 1N83YPu7btXYadPS1neB9zX7X1QTdpyZQ

## History of OpenRGB

* OpenRGB is a continuation of OpenAuraSDK, which itself was created out of reverse engineering work done on the Keyboard Visualizer project.  For a complete history of the RGB projects that led to OpenRGB's creation, see the [History page](https://gitlab.com/OpenRGBDevelopers/OpenRGB-Wiki/-/blob/stable/History-of-OpenRGB.md).

## Contributing

* Want to contribute support for a new device?  Check out the [RGBController API](Documentation/RGBControllerAPI.md) page for documentation of how OpenRGB implements device control.
* Want to create a new OpenRGB SDK client implementation?  Check out the [OpenRGB SDK Documentation](Documentation/OpenRGBSDK.md) page for documentation of how the OpenRGB SDK network protocol functions.
* Please read the [Contributing Guidelines](CONTRIBUTING.md) before starting work on your new changes.

## OpenRGB SDK

* OpenRGB provides a network interface for controlling supported RGB devices from other software.  These projects implement the OpenRGB SDK and provide additional ways for you to control your lighting setup.

  * [OpenRGB Python Client](https://github.com/jath03/openrgb-python) (by jath03)
  * [OpenRGB Python Client (deprecated)](https://github.com/bahorn/OpenRGB-PyClient) (by bahorn)  
  * [OpenRGB Node.js Client](https://github.com/vlakreeh/openrgb) (by vlakreeh)
  * [D-Bus Connector for OpenRGB](https://github.com/Vinno97/OpenRGB-DBus-Connector) (by Vinno97)
  * [OpenRGB.NET - C# OpenRGB Client](https://github.com/diogotr7/OpenRGB.NET) (by diogotr7)
  * [OpenRGB-Client - Java Client](https://gitlab.com/mguimard/openrgb-client) (by morg)
  * [OpenRGB-SDK - NodeJS client](https://www.npmjs.com/package/openrgb-sdk) (by Mola19)
  * [OpenRGB-cppSDK - C++ client](https://github.com/Youda008/OpenRGB-cppSDK) (by Youda008)
  * [openrgb-rs2 - Rust client](https://github.com/Achtuur/openrgb-rs2) (by nicoulaj & Achtuur)

## Applications Supporting OpenRGB SDK

* While OpenRGB itself only provides control over the lighting effects built into hardware, several open source applications can use the OpenRGB SDK to provide synchronized lighting effects for your devices.

  * [Keyboard Visualizer](https://gitlab.com/CalcProgrammer1/KeyboardVisualizer) (by CalcProgrammer1)
  * [OpenRGB E1.31 Receiver](https://gitlab.com/CalcProgrammer1/OpenRGBE131Receiver) (by me)
  * [Aurora](https://github.com/Aurora-RGB/Aurora) (OpenRGB support added by diogotr7)
  * [Artemis](https://github.com/Artemis-RGB/Artemis) (OpenRGB support added by diogotr7)
  * [RemoteLight](https://github.com/Drumber/RemoteLight) (by Drumber, requires OpenRGB plugin)
  * [OpenRGB-python-FX](https://github.com/herosilas12/OpenRGB-python-FX) (by herosilas12)
  * [AllMyLights](https://github.com/sparten11740/allmylights) (by sparten11740)
  * [OpenRGBRemote](https://gitlab.com/mguimard/openrgbremote) (by morg)
  * [PiLED](https://github.com/PolisanTheEasyNick/PiLED) (by PolisanTheEasyNick)

## OpenRGB Plugins

* OpenRGB provides a plugin interface for adding features to the OpenRGB application.  The following projects provide additional functionality in the form of plugins.

  * [OpenRGB Effects Plugin](https://gitlab.com/OpenRGBDevelopers/OpenRGBEffectsPlugin) (by herosilas12, morg)
  * [OpenRGB Visual Map Plugin](https://gitlab.com/OpenRGBDevelopers/OpenRGBVisualMapPlugin) (by morg)
  * [OpenRGB E1.31 Receiver Plugin](https://gitlab.com/OpenRGBDevelopers/OpenRGBE131ReceiverPlugin) (by CalcProgrammer1)
  * [OpenRGB Scheduler Plugin](https://gitlab.com/OpenRGBDevelopers/OpenRGBSchedulerPlugin) (by morg)
  * [OpenRGB Skin Plugin](https://gitlab.com/OpenRGBDevelopers/openrgbskinplugin) (by morg)
  * [OpenRGB Hardware Sync Plugin](https://gitlab.com/OpenRGBDevelopers/OpenRGBHardwareSyncPlugin) (by morg)
  * [OpenRGB Http Hook Plugin](https://gitlab.com/OpenRGBDevelopers/OpenRGBHttpHookPlugin) (by morg)
  * [OpenRGB Razer Extras Plugin](https://gitlab.com/OpenRGBDevelopers/OpenRGBRazerExtrasPlugin) (by morg)
  * [OpenRGB Fan Hardware Sync Plugin](https://gitlab.com/OpenRGBDevelopers/OpenRGBFanSyncPlugin) (by Shady)
  * [OpenRGB Ambient Plugin](https://github.com/krojew/OpenRGB-Ambient) (by krojew)

## Projects Used

* OpenRGB directly relies upon these projects.
  * PawnIO: https://pawnio.eu/
  * libusb: https://github.com/libusb/libusb
  * hidapi: https://github.com/libusb/hidapi
  * libe131: https://github.com/hhromic/libe131
  * NVFC: https://github.com/graphitemaster/NVFC
  * Qt-Plus (ColorWheel): https://github.com/liuyanghejerry/Qt-Plus
  * AMD ADL Libraries: https://github.com/GPUOpen-LibrariesAndSDKs/display-library
  * hueplusplus: https://github.com/enwi/hueplusplus
  * httplib: https://github.com/yhirose/cpp-httplib
  * mdns: https://github.com/mjansson/mdns
  * macUSPCIO: https://github.com/ShadyNawara/macUSPCIO

## Projects Researched

* While no code from these projects directly made its way into OpenRGB, these projects have been invaluable resources for protocol information.

  * OpenRazer: https://github.com/openrazer/openrazer
  * OpenRazer-Win32: https://github.com/CalcProgrammer1/openrazer-win32
  * ckb-next: https://github.com/ckb-next/ckb-next
  * linux_thermaltake_riing: https://github.com/chestm007/linux_thermaltake_riing
  * Aura Addressable Header Controller: https://gitlab.com/cneil02/aura-addressable-header-controller
  * OpenPyAURA: https://gitlab.com/thelastguardian/openpyaura
  * AsrLed: https://github.com/EUA/AsrLed
  * asrock-leds: https://github.com/RattyDAVE/asrock-leds
  * hue-plus: https://github.com/kusti8/hue-plus
  * rogauracore: https://github.com/wroberts/rogauracore
  * msi-rgb: https://github.com/nagisa/msi-rgb
  * OpenCorsairLink: https://github.com/audiohacked/OpenCorsairLink
  * msi-keyboard: https://github.com/bparker06/msi-keyboard
  * rivalcfg: https://github.com/flozz/rivalcfg
  * VRMTool: https://github.com/rbrune/VRMtool
  * g810-led: https://github.com/MatMoul/g810-led
  * liquidctl: https://github.com/jonasmalacofilho/liquidctl
  * kraken-unleashed: https://github.com/Cesarsk/kraken-unleashed
  * Annemone: https://github.com/manualmanul/Annemone
  * libcmmk: https://github.com/chmod222/libcmmk
  * Signal RGB Plugins: https://gitlab.com/signalrgb/signal-plugins/-/tree/master/Plugins
  * k550-macos: https://github.com/vookimedlo/ck550-macos/tree/master
  * luxafor-python: https://github.com/vmitchell85/luxafor-python
  * dreamcheekyusb: https://github.com/gbrayut/dreamcheekyusb
  * omen-light: https://github.com/chiahsing/omen-light
  
