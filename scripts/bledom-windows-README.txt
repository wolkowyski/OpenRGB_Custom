OpenRGB + ELK-BLEDOM Bluetooth LE support (Windows x64)
=======================================================

Version: {VERSION}

Unofficial OpenRGB build (release 1.2, master as of 19 Nov 2026) with a
driver for ELK-BLEDOM Bluetooth LE LED strips (Lambo Tech and others).
Source code: https://github.com/wolkowyski/OpenRGB_Custom

Run
---
1. Unzip anywhere and run OpenRGB.exe (no install needed).
2. Settings > Manually Added Devices > Add Device > ELK-BLEDOM (Bluetooth LE)
3. Enter a name and the strip's MAC address (e.g. FF:FF:10:E0:4D:84;
   you can find it with the nRF Connect app on your phone).
4. Save and Rescan. Close the strip's phone app first: the strip only
   accepts one Bluetooth connection at a time.

Modes: Direct, Breathing, Flashing, Jump (7 Colors), Jump (RGB),
Cross Fade (pick 2 colors) and Off.
The built-in effects have a speed control; some strips ignore their
brightness slider.

EVGA RTX 30 cards
-----------------
This build also fixes a bug where OpenRGB reset the ARGB header of EVGA
Ampere cards to 1 LED, so only one LED of the fans plugged into the card
lit up. If yours is stuck at 1 LED: select the card, choose the
"Addressable Header" zone, click Edit Device, set the real LED count,
then click Save To Device.

Notes
-----
- RAM and some motherboard/GPU lighting need OpenRGB to run as
  administrator with the PawnIO driver installed (https://pawnio.eu).
  The Bluetooth strip works without it.
- Requires the Microsoft Visual C++ Redistributable (x64), which most
  PCs already have: https://aka.ms/vs/17/release/vc_redist.x64.exe

OpenRGB is licensed under the GNU GPL v2 (see LICENSE). This build is
not affiliated with the OpenRGB project.
