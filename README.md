<p align="center">
  <img src="docs/img/banner-en.jpg" alt="T-Field UI for Meshtastic: field communication, map and navigation" width="100%">
</p>

# T-Field UI

**English** · [Español](README.es.md)

[![Tests](https://github.com/Roberto-Larregla/t-field-ui/actions/workflows/pruebas-de-t-field-1-0.yml/badge.svg)](https://github.com/Roberto-Larregla/t-field-ui/actions/workflows/pruebas-de-t-field-1-0.yml)
[![Firmware](https://github.com/Roberto-Larregla/t-field-ui/actions/workflows/firmware-de-t-deck-1-0.yml/badge.svg)](https://github.com/Roberto-Larregla/t-field-ui/actions/workflows/firmware-de-t-deck-1-0.yml)

A field user interface for the **LILYGO T-Deck Plus** running **Meshtastic**: messaging, a map with UTM coordinates, GPX tracks, team tracking and SOS. It replaces the standard Meshtastic screen interface and works with any other Meshtastic node, the phone app and repeaters.

The interface comes in **English and Spanish**, with a **light, dark or automatic** theme (dark from sunset to sunrise).

> **Version 1.0**, tested on the T-Deck Plus. Download it from [Releases](https://github.com/Roberto-Larregla/t-field-ui/releases/latest). If something doesn't work, please report it in [Issues](https://github.com/Roberto-Larregla/t-field-ui/issues).

![T-Field UI screens, light and dark](docs/img/screens-en.png)

## Features

- **Home:** colored tiles that are also the shortcuts (1 Messages, 2 Team, 3 Map, 4 Settings, SOS). Time; the sun's arc from sunrise to sunset (at night, the moon's); own battery (a lightning bolt when plugged in) and GPS (while it searches, three dots that light up in turn and, with no position yet, a satellite crossing the arc); distance, an arrow pointing to each teammate, height difference, battery and signal (green, amber or red); latest chats and quick replies; the Map tile shows when a track is being recorded.
- **Messages:** one tab per chat or channel (switch with ← →), a full-width conversation showing how far away the sender is (scroll it with your finger, or with the trackball: ↑ ↓ step through older messages), one-tap quick replies (the pencil edits them; long-press one to edit it), a byte counter (Meshtastic's real limit) and shared waypoints you can open on the map. Tapping the sender's name opens their card (Backspace returns to the chat). Days are separated (Today, Yesterday, the weekday, the date); next to the time of your messages, ✓ when they leave the radio and ✓✓ when the recipient confirms (direct chats only: on a channel Meshtastic doesn't confirm who got it); a failure is spelled out: "Unconfirmed" if nobody confirmed it, "Key error" if the other device couldn't decrypt it. Delete one chat's messages (press twice; the tab stays), all chats, or messages older than 1, 7 or 30 days.
- **Map:** base map tiles from the SD card or a UTM grid; waypoints (P1, P2…), recorded GPX tracks (R1, R2…; "Record" asks for a second tap), a multi-segment ruler and each teammate's trail. It stays clean, with no names on top: tap a marker (or step through them with ← →) to get its card with distance and height difference, and the **layers** button shows or hides each layer (my team, other mesh nodes, shared points, my points) and picks which ones carry names, per layer or, inside a layer, one by one. Whoever is out of view shows up at the edge with an arrow.
- **Team:** a tile per teammate with distance and bearing (arrow), height difference, battery and signal (green, amber or red); "my team" and the whole mesh, scrolling down when they don't fit (with "5–8 of 12"); a card for each node with its actions, request positions from everyone, and traceroute. Pull down from the top to refresh the list (in "my team" it also requests positions); the whole mesh lists the available nodes (heard in the last hour) first and the rest below, greyed out. A battery reading older than an hour is greyed out and the card says how old it is; requesting a teammate's position also asks for their battery if it's old.
- **SOS:** sent on the channel and directly to each teammate, showing who received it. An SOS from someone else leaves a red strip at the top, on every screen and also when locked, until you see it (tap it to open the chat); it turns the screen on and rings even with the sound set to "nothing". If it's cancelled, the strip turns amber.
- **Settings:** four one-tap modes (Field, Saver, Night and Camp: brightness, screen timeout, keyboard light, theme and how often your position is sent); hold a mode to change what it sets, and change anything by hand and the mode shows as "custom". Below them, All settings: display (including touchscreen calibration, as in Meshtastic: tap the tip of an arrow in each corner), GPS (on top, the GPS status: satellites in use, 2D or 3D, accuracy, last reading, altitude, UTM position and HDOP/PDOP; how often your position and battery are sent), messages (with sound and tone), map, a private channel with encrypted invitations, SOS, node and time, and radio, with switches for yes/no options.
- **Dark mode:** no glare at night, with the base map dimmed. On the T-Deck's IPS screen it doesn't save battery: the backlight does that.
- **Keyboard and trackball:** everything works without touching the screen. Backspace goes back; in a text box, only after you tap it, press the trackball on it or start typing (the cursor shows up): then it deletes. Enter, or pressing the trackball, moves to the next option without activating it; tapping outside the box, or rolling the trackball up or down, stops typing. The trackball responds to the first movement, and a sideways brush while rolling down doesn't change a value.
- **Screen lock:** when the screen turns off it comes back locked. Hold the trackball for a second (or tap the padlock on Home) to lock it, and hold it again to unlock. The lock screen shows the time, battery, GPS, a recording track or an active SOS, and the chats with new messages: who wrote and what they said. While locked, touches do nothing and only the keys and the trackball wake the screen, which turns off again after 10 s.

## Installation

There are two ways: flash the ready-built firmware (simplest) or build it.

### Ready-built firmware (recommended)

You need the T-Deck, a USB-C **data** cable (some only charge) and a computer with Chrome or Edge.

1. **Standard Meshtastic:** in the [Meshtastic Web Flasher](https://flasher.meshtastic.org) pick the T-Deck and the newest 2.8 version (T-Field UI v1.0 is based on 2.8.3), tick "Full Erase and Install" and install. That prepares the device's memory.
2. **Download** `t-field-ui-v1.0-t-deck.factory.bin` from [the latest release](https://github.com/Roberto-Larregla/t-field-ui/releases/latest).
3. **Download mode:** turn the T-Deck off, hold the **trackball** down, turn it on and release the trackball after 2 or 3 seconds. The screen stays black.
4. **Flash:** open [esptool-js](https://espressif.github.io/esptool-js/), press Connect and pick the "USB JTAG/serial" port. In Flash Address type `0x0`, pick the file and press Program. Do not use Erase.
5. Turn the T-Deck off and on again, without pressing the trackball. The T-Field UI home screen appears.

To move to a new version, repeat steps 2 to 5: the device settings are kept.

### Building the firmware

T-Field UI is installed by building the Meshtastic firmware with a version of [`device-ui`](https://github.com/meshtastic/device-ui) (the library that draws Meshtastic's screen) that shows T-Field UI. Only one line of the firmware changes.

#### What you need

- A LILYGO **T-Deck Plus**. The T-Deck without "Plus" also works, but it has no GPS.
- A USB-C **data** cable (some cables only charge).
- A computer with Windows, macOS or Linux, [VS Code](https://code.visualstudio.com) and the [PlatformIO](https://platformio.org/install/ide?install=vscode) extension. If you prefer the terminal, [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html) is enough.
- [Git](https://git-scm.com/downloads).
- Optional: a microSD card for base maps, tracks and waypoints.

If the T-Deck has never run Meshtastic, install the standard firmware first with the [Meshtastic Web Flasher](https://flasher.meshtastic.org) ("Full Erase and Install"). That prepares the device's memory.

#### 1. Download the Meshtastic firmware

In a terminal:

```sh
git clone https://github.com/meshtastic/firmware.git
cd firmware
git checkout fe89ac1ddbbe02cdcc4d15a33f1967f5dcd55daa
git submodule update --init
```

T-Field UI is built against that commit.

#### 2. Point the firmware to the T-Field UI version of device-ui

Open `platformio.ini` (in the `firmware` folder) and find the `[device-ui_base]` section. Replace the line that starts with `https://github.com/meshtastic/device-ui/archive/` with:

```ini
	https://github.com/Roberto-Larregla/device-ui/archive/bc5efa47995eaaa460a2ee91b3f176d9ad3ab178.zip
```

Keep the tab at the start of the line. Nothing else in the firmware changes: the radio, the mesh, GPS and encryption are still Meshtastic's.

#### 3. Build and install

1. Open the `firmware` folder in VS Code. PlatformIO downloads what it needs the first time; that can take a while.
2. Choose the **`env:t-deck-tft`** environment (PlatformIO bar at the bottom of the window).
3. Put the T-Deck in download mode: switch it **off**, press and hold the **trackball**, switch it **on**, and release the trackball after 2–3 seconds. The screen stays black.
4. Connect the T-Deck to the computer with the USB-C cable and click **Upload** (the → arrow in the PlatformIO bar).
5. When it finishes, switch the T-Deck off and on again.

From the terminal, steps 2 and 4 are: `pio run -e t-deck-tft -t upload`

The firmware keeps the device's Meshtastic settings (region, channels, node name). To go back to the standard interface, install the official firmware again with the Web Flasher.

If the build stops with `IncompatiblePlatform` and `PlatformIO Core v6.2.0-post.1`, it is a known problem of the ESP32 platform's second build pass. Run this once and build again:

```sh
~/.platformio/penv/bin/python -m ensurepip
~/.platformio/penv/bin/python -m pip install "pioarduino==6.2.0"
```

On Windows the folder is `%USERPROFILE%\.platformio\penv\Scripts\`.

### microSD card (optional)

Format the card as FAT32 or exFAT. T-Field UI reads base maps from `/maps` and creates the `/tfield` folder for its own files:

```
/maps/<name>/<z>/<x>/<y>.png       base map: 256 × 256 px PNG tiles
/maps/<name>/<name>.pmtiles        or a single PMTiles archive (PNG tiles)
/tfield/rutas/                     recorded tracks (GPX)
/tfield/puntos.gpx                 waypoints (GPX)
```

Each folder in `/maps` is a base map: the button at the top of the map shows the current one and lets you pick another. The map opens at a zoom level the base map has; you can zoom up to two levels past its last one (its tiles are shown enlarged) or before its first one (its tiles are joined, scaled down). Without a card, or outside the tiles, the map shows a UTM grid. GPX files open in QGIS, Google Earth and most GPS apps.

The card is looked for only at startup: if you insert it with the T-Deck on, restart it. Without a card, "Record", "Mark" and "Routes" are greyed out with a "no SD card" note; points your team shares still show, but are lost when you turn it off.

To make tiles from your own maps in [QGIS](https://qgis.org): *Processing Toolbox › Raster tools › Generate XYZ tiles (Directory)*, PNG format, zoom 10 to 17. Copy the output folder into `/maps`.

### First setup on the device

Settings is tile 4 on the home screen (or the `4` key).

1. **Settings › Display:** language, theme and brightness. The modes at the top change several settings at once.
2. **Settings › Radio:** the **LoRa region** of your country (see [Meshtastic's list](https://meshtastic.org/docs/configuration/region-by-country/)) and the **preset**. Every device in the group needs the same region and preset. Applying restarts the radio.
3. **Settings › Node & time:** short name (4 characters), long name and time zone.
4. **Team › Whole mesh:** open each teammate's card and choose **Add to team**. They then appear on the home screen with distance and bearing. Adding someone also creates the **team's private channel** (if there isn't one yet) and sends them the invitation: your exact position only travels through that channel (see Known limitations). If that person also has you in their team, they join on their own; otherwise they tap "Join" on the message. The invitation is end-to-end encrypted, so it goes out once your T-Deck knows that node's public key (once it has heard it announce itself). Each teammate's card shows whether they're in the channel.
5. **Settings › Private channel:** the channel's name, a new key, or inviting again.
6. **Settings › SOS:** choose who receives your SOS.

## Known limitations

- **Position and battery (Meshtastic 2.8):** for privacy, Meshtastic no longer shares your position on a public channel such as LongFast (at most to within ~700 m) nor your battery, unless asked to. T-Field shares the battery as each mode says (every 30 min at the most: Meshtastic won't send it more often on a public channel) and the exact position only through the team's private channel. Nodes outside that channel don't see your position.
- **Sound:** in Settings › Messages choose what rings (all messages, direct messages only or nothing) and the tone, which plays as you pick it. It plays through the T-Deck's speaker; Meshtastic sets the volume. Shared waypoints don't ring. A received SOS always rings, even with "nothing".
- **Private channel and shared waypoints:** the "Join" and "Show on map" buttons work between devices running T-Field UI. Other Meshtastic apps receive shared waypoints as standard waypoints.
- **Direct messages** are end-to-end encrypted, so each device needs the other's public key, which it learns when the other device announces itself on the mesh. If you see "Key error", one of them doesn't have it or keeps an old one (this happens when the other device was reinstalled with a full erase): remove that node from the node list of the device holding the old key (with the Meshtastic app) and wait for it to announce itself again.
- **No Bluetooth:** T-Field doesn't use Bluetooth or the Meshtastic app: while Bluetooth is on, Meshtastic passes nothing to the screen. If the T-Deck starts with it on, T-Field turns it off and the T-Deck restarts.
- **If it restarts on its own:** Settings › Node & time says why the last restart nobody asked for happened (software fault, watchdog, voltage drop, battery ran out or Meshtastic) and when; if it got stuck, also what it was doing (for instance "unlocking", or whether it had just woken from Meshtastic's sleep).
- **Track recording** asks the GPS for a fix every few seconds while it records, which uses more battery; the previous interval comes back when you stop.

## For developers

- `include/tfield/`, `src/`: the interface (C++17, LVGL 9). It knows nothing about Meshtastic: an adapter fills its data (`set_team`, `add_message`, `set_position`…) and answers its hooks (`on_send_text`, `on_sos`, `on_settings`, `on_save_file`…).
- The adapter is [`TFieldView`](https://github.com/Roberto-Larregla/device-ui/blob/master/source/graphics/TFT/TFieldView.cpp) in the device-ui fork. The fork's `library.json` pins the T-Field UI commit it uses.
- `sim/` and `tests/`: a simulator and automated tests, built with CMake. They run on every push ([Tests](https://github.com/Roberto-Larregla/t-field-ui/actions/workflows/pruebas-de-t-field-1-0.yml)). [Firmware](https://github.com/Roberto-Larregla/t-field-ui/actions/workflows/firmware-de-t-deck-1-0.yml) builds the T-Deck firmware with the current code; a `vX.Y` tag (or running it by hand with the version) also publishes the version in [Releases](https://github.com/Roberto-Larregla/t-field-ui/releases) with its `.factory.bin`. [Web simulator](https://github.com/Roberto-Larregla/t-field-ui/actions/workflows/simulador-web-de-t-field-1-0.yml) leaves the browser simulator in the `simulador` branch.
- Limits sized for the T-Deck (ESP32-S3, 8 MB PSRAM): 60 messages per chat and 600 in total, a 200-point trail per teammate, 10 base-map tiles in memory. Only what changes is redrawn.

<details>
<summary>Regenerate the fonts</summary>

From the `fonts/` folder (each `.c` file records in its header the exact command used):

```sh
npm i -g lv_font_conv
lv_font_conv --no-compress --bpp 4 --size 12 --font src/AtkinsonHyperlegible-Regular.ttf \
  -r 0x20-0x7E -r 0xA0-0xFF -r 0x2013,0x2014,0x2022,0x2026,0x2039,0x203A,0x2212 \
  --format lvgl --lv-include lvgl.h --lv-font-name tfield_font_12 -o tfield_font_12.c
```

The pictograms (`tfield_pictos.c`) come from Tabler Icons via `pictos.py` (needs `rsvg-convert` and Pillow):

```sh
npm pack @tabler/icons@3 && tar xzf tabler-icons-*.tgz
python3 pictos.py package/icons/outline > tfield_pictos.c
```

The contour lines on the startup screen and the empty screens (`tfield_topo.c`) are real places in Chile: `topo.py` draws them from the crops in `relieve/` (Mapzen Terrain Tiles on AWS, mostly SRTM in Chile; [attribution](https://github.com/tilezen/joerd/blob/master/docs/attribution.md)). Needs numpy, scipy, contourpy and Pillow: `python3 topo.py`.

The screen image at the top of this README is built from the simulator's captures, from the repository root:

```sh
./build/sim_png /tmp/es es claro && ./build/sim_png /tmp/eso es oscuro
python3 sim/raw2png.py /tmp/es && python3 sim/raw2png.py /tmp/eso
python3 sim/composite.py /tmp/es /tmp/eso docs/img/pantallas.png es
```

(the same with `en` for `docs/img/screens-en.png`). To put the current home screen on the device in both banners (`banner-es.jpg`, `banner-en.jpg`) and in `social-preview.png`, with light-theme captures in Spanish and English (needs OpenCV):

```sh
./build/sim_png /tmp/en en claro && python3 sim/raw2png.py /tmp/en
python3 sim/banner.py /tmp/es /tmp/en
```
</details>

## Credits

- **Author:** Roberto Larregla.
- Developed with help from **Claude**.
- [LVGL](https://lvgl.io) (MIT) and [Meshtastic](https://meshtastic.org) (GPL-3.0).
- [Atkinson Hyperlegible](https://www.brailleinstitute.org/freefont/) font by the Braille Institute (SIL Open Font License 1.1, see `fonts/OFL.txt`).
- Pictograms from [Tabler Icons](https://tabler.io/icons) (MIT).

## License

GPL-3.0, the same as `meshtastic/device-ui`. See [LICENSE](LICENSE).
