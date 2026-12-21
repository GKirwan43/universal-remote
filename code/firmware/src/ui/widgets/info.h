#pragma once
#include <Arduino.h>
#include "ui/layout.h"

// Read-only "label: value" rows with an optional highlighted button underneath.
// No hover or selection on the rows; the button is always the highlighted one, so Centre
// on the page presses it.
//
//   static const InfoRow ROWS[] = {{"SSID", wifiSsid}, {"MAC", mac}};
//
//   draw():     infoDraw(ROWS, ITEM_COUNT(ROWS), "Disconnect");   // button label may be nullptr
//
// Rows are 10 px tall (up to 3 fit above the button) from the top of the body, or without a button 12 px
// tall (up to 4) and centred; long values are cut short with ".".
// Draws inside the page body only.

struct InfoRow
{
  const char *label;                  // shown as "label: value"
  String (*value)();                  // called on every draw
};

constexpr int INFO_BUTTON_H = FONT_H + 6;
constexpr int INFO_BUTTON_Y = SCREEN_H - INFO_BUTTON_H - 2;   // near the bottom of the body

void infoDraw(const InfoRow *rows, int count, const char *button = nullptr);
