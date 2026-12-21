#pragma once
#include <stdint.h>

// All hardware settings live here. No other file should contain a pin number.
// The BOARD_* flag comes from the environment in platformio.ini.

// ---- Screen (same on both boards) ----
constexpr int SCREEN_W = 128;
constexpr int SCREEN_H = 64;
constexpr uint8_t OLED_ADDR = 0x3C;

// ---- Name and pins (differ per board) ----
#if defined(BOARD_S3_DEV)
  // ESP32-S3 DevKitC-1 on the bench. Same pins as code/hardware_tests.
  constexpr const char *BOARD_NAME = "S3 DevKitC-1";   // Settings > About
  constexpr const char *FW_FILE = "s3_dev.bin";        // this board's file in a release (net/updater)
  constexpr int PIN_SDA = 8;
  constexpr int PIN_SCL = 9;
  // Order: up, down, left, right, centre, back (adjust to match your wiring)
  constexpr int BTN_PINS[] = {1, 2, 42, 41, 40, 39};
  // Passive buzzer / small speaker: pin -> speaker -> GND (add a transistor for a louder speaker).
  constexpr int PIN_BUZZER = 4;

#elif defined(BOARD_C3_XIAO)
  // Seeed XIAO ESP32-C3. I2C uses the XIAO defaults (D4 / D5).
  constexpr const char *BOARD_NAME = "XIAO ESP32-C3";
  constexpr const char *FW_FILE = "c3_xiao.bin";
  constexpr int PIN_SDA = 6;
  constexpr int PIN_SCL = 7;
  // TODO: choose real pins once the board is wired (prefer GPIO0-5 for deep-sleep wake).
  constexpr int BTN_PINS[] = {-1, -1, -1, -1, -1, -1};
  // TODO: choose a real pin. -1 = no speaker (sound calls do nothing).
  constexpr int PIN_BUZZER = -1;

#else
  #error "No board selected: build with -e s3_dev or -e c3_xiao"
#endif

constexpr int BTN_COUNT = sizeof(BTN_PINS) / sizeof(BTN_PINS[0]);
