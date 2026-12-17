#pragma once

// Things the header shows. Whoever owns Wi-Fi / the fuel gauge updates these.
struct UiStatus
{
  int  wifiBars   = 0;    // 0 = disconnected, 1..4 = signal strength
  int  batteryPct = 100;  // 0..100
  bool charging   = false;
};
extern UiStatus uiStatus;
