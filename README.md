<div align="center">

# 🎛️ Pocket Universal Remote

**A tiny, iPod-style remote for your smart home.**<br>
OLED screen, six buttons, USB-C charging, and a fully 3D-printed case.

![Status](https://img.shields.io/badge/status-work_in_progress-orange)
![ESP32-C3](https://img.shields.io/badge/ESP32--C3-XIAO-E7352C?logo=espressif&logoColor=white)
![Home Assistant](https://img.shields.io/badge/Home_Assistant-planned-18BCF2?logo=homeassistant&logoColor=white)
![OpenSCAD](https://img.shields.io/badge/case-OpenSCAD-F9D72C)

<img src="models/previews/rounded_edges.png" alt="3D render of the remote" width="380">

</div>

## What is it?

A universal remote that fits in your pocket. The first goal is controlling **Home Assistant** over Wi-Fi, with more functionality coming soon.

> 🚧 **Early days:** the case is designed but not yet printed, and the main firmware hasn't been started. Only the hardware tests exist so far.

## Hardware

| Part | Details |
|---|---|
| 🧠 Board | Seeed XIAO ESP32-C3 |
| 🖥️ Screen | 0.96" SSD1306 OLED, 128 x 64, I2C |
| 🎮 Buttons | D-pad (up, down, left, right), centre and back |
| 🔋 Battery | 700 mAh LiPo (702540), charged over USB-C |
| 📦 Case | 46 x 100 x 16.5 mm, 3D printed |

<div align="center">
<img src="models/previews/assembly.png" alt="Cutaway render showing the battery, buttons and board" width="420">
<br><em>Inside: battery behind the screen, USB-C at the bottom</em>
</div>

## Roadmap

- [x] Design the case
- [x] Write the screen and button tests
- [ ] Print and fit-test the case
- [ ] Main firmware with on-screen menus
- [ ] Home Assistant control
- [ ] More functionality 👀

## What's in here

| Folder | Contents |
|---|---|
| [`code/hardware_tests`](code/hardware_tests) | PlatformIO tests for the screen and buttons (these run on an ESP32-S3 DevKitC-1) |
| [`models`](models) | OpenSCAD source, STLs and the [full build guide](models/README.md) |

## Try the hardware tests

With [PlatformIO](https://platformio.org/) installed:

```bash
cd code/hardware_tests
pio run -e oled_test -t upload     # screen test
pio run -e button_test -t upload   # button test
```
