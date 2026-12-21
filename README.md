<div align="center">

# Pocket Universal Remote

**A tiny, iPod-style remote for your smart home.**<br>
OLED screen, six buttons, USB-C charging, and a fully 3D-printed case.

![Status](https://img.shields.io/badge/status-work_in_progress-orange)
![ESP32-C3](https://img.shields.io/badge/ESP32--C3-XIAO-E7352C?logo=espressif&logoColor=white)
![Home Assistant](https://img.shields.io/badge/Home_Assistant-supported-18BCF2?logo=homeassistant&logoColor=white)
![OpenSCAD](https://img.shields.io/badge/case-OpenSCAD-F9D72C)

<img src="models/previews/rounded_edges.png" alt="3D render of the remote" width="380">

</div>

## What is it?

A universal remote that fits in your pocket. It controls **Home Assistant** and **Spotify** over Wi-Fi, and has a few games: Snake, Flappy Bird, Glider and Box Blaster.

> **Work in progress:** the firmware runs on an ESP32-S3 bench board. The pins for the buttons and speaker of the real board (XIAO ESP32-C3) still have to be chosen.

## Hardware

| Part | Details |
|---|---|
| Board | Seeed XIAO ESP32-C3 |
| Screen | 0.96" SSD1306 OLED, 128 x 64, I2C |
| Buttons | D-pad (up, down, left, right), centre and back |
| Battery | 700 mAh LiPo (702540), charged over USB-C |
| Case | 49 x 100.5 x 20 mm, 3D printed |

<div align="center">
<img src="models/previews/assembly.png" alt="Cutaway render showing the battery, buttons and board" width="420">
<br><em>Inside: battery behind the screen, USB-C at the bottom</em>
</div>

## Roadmap

- [x] Design the case
- [x] Write the screen and button tests
- [ ] Print and fit-test the case
- [x] Main firmware with on-screen menus
- [x] Home Assistant control
- [x] Spotify player
- [x] Games
- [ ] More functionality

## What's in here

| Folder | Contents |
|---|---|
| [`code/firmware`](code/firmware) | The main firmware (PlatformIO). Settings for each board are in `src/config/board.h` |
| [`code/emulator`](code/emulator) | The same screens in a browser, for trying things without the hardware |
| [`code/hardware_tests`](code/hardware_tests) | PlatformIO tests for the screen and buttons (these run on an ESP32-S3 DevKitC-1) |
| [`models`](models) | OpenSCAD source, STLs and the [full build guide](models/README.md) |

## Try the emulator

Open [`code/emulator/index.html`](code/emulator/index.html) in a browser: everything is simulated. For the real Home Assistant and Spotify, run `node server.js` in that folder and open http://127.0.0.1:8888.

## Build the firmware

With [PlatformIO](https://platformio.org/) installed:

```bash
cd code/firmware
pio run -e s3_dev -t upload    # ESP32-S3 DevKitC-1, the bench board
pio run -e c3_xiao -t upload   # XIAO ESP32-C3, the real one
```

## Release an update

The remote installs new versions itself, from this repository's GitHub releases (**Settings > Updates**, or the settings website). To publish one, set `FW_VERSION` in `code/firmware/src/config/version.h`, commit, then push a matching tag:

```bash
git tag v0.2.0
git push origin v0.2.0
```

GitHub Actions builds the firmware for both boards and creates the release.

## Try the hardware tests

```bash
cd code/hardware_tests
pio run -e oled_test -t upload     # screen test
pio run -e button_test -t upload   # button test
```
