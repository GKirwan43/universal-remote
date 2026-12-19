#pragma once
#include <Adafruit_GFX.h>

// Icon engine + icon library.
//
// An icon is a fixed-size glyph that is either:
//   - procedural: a function that draws with GFX primitives, or
//   - a bitmap:   1-bit data in drawBitmap packing (MSB first).
// `value` lets one icon show a level (Wi-Fi bars, battery percent); icons that don't need it ignore it.
struct Icon
{
  uint8_t w, h;
  void (*draw)(Adafruit_GFX &g, int x, int y, int value);   // (x, y) = top-left; null for bitmap icons
  const uint8_t *bitmap;                                    // null for procedural icons
};

constexpr Icon makeIcon(uint8_t w, uint8_t h, void (*draw)(Adafruit_GFX &, int, int, int))
{
  return {w, h, draw, nullptr};
}

constexpr Icon makeBitmapIcon(uint8_t w, uint8_t h, const uint8_t *bitmap)
{
  return {w, h, nullptr, bitmap};
}

void drawIcon(Adafruit_GFX &g, const Icon &icon, int x, int y, int value = 0);

// ============================ Library ============================

// The icon library: every icon in the project is listed here and drawn in icons.cpp.
//
// To add one:
//   1. Declare it below.
//   2. In icons.cpp, write its draw function and define it:
//        const Icon ICON_FOO = makeIcon(32, 32, drawFoo);              // procedural
//        const Icon ICON_FOO = makeBitmapIcon(32, 32, FOO_BITS);       // bitmap
// Draw with drawIcon(display(), ICON_FOO, x, y[, value]).

// ---- Menu (32 x 32) ----
extern const Icon ICON_LIGHTS;
extern const Icon ICON_HOME_ASSISTANT;
extern const Icon ICON_SCENES;
extern const Icon ICON_MEDIA;
extern const Icon ICON_CLIMATE;
extern const Icon ICON_SETTINGS;
extern const Icon ICON_BLINDS;
extern const Icon ICON_LOCKS;
extern const Icon ICON_FANS;
extern const Icon ICON_CAMERAS;
extern const Icon ICON_POWER;
extern const Icon ICON_MUSIC;               // two beamed notes (Spotify)

// ---- Playback ----
extern const Icon ICON_SM_PLAY;             // 4 x 7, same ink height as the font
extern const Icon ICON_SM_PAUSE;            // 5 x 7
extern const Icon ICON_PLAY;                // 14 x 14
extern const Icon ICON_PAUSE;               // 14 x 14

// ---- Arrows (7 x 11) ----
extern const Icon ICON_CHEVRON_LEFT;
extern const Icon ICON_CHEVRON_RIGHT;

// ---- List icons (8 x 8, for ui/widgets/list) ----
extern const Icon ICON_SM_WIFI;
extern const Icon ICON_SM_INFO;

// ---- Header ----
extern const Icon ICON_BACK;                // 5 x 7, "<" shown when Back is available

// ---- Status bar (take a value) ----
extern const Icon ICON_WIFI;                // 11 x 8, value = bars: 0 = disconnected, 1..4
extern const Icon ICON_BATTERY;             // 15 x 7, value = percent 0..100
extern const Icon ICON_BATTERY_CHARGING;    // 15 x 7, value = percent 0..100
