#include "ui/header.h"
#include "ui/status.h"
#include "ui/layout.h"
#include "drivers/display.h"
#include "ui/icons.h"

void drawHeader(const char *pageName)
{
  auto &d = display();
  d.setTextSize(1);
  d.setTextColor(SSD1306_WHITE);
  d.setCursor(2, 4);                       // 8 px text centred in the 16 px band
  d.print(pageName);

  const Icon &bat = uiStatus.charging ? ICON_BATTERY_CHARGING : ICON_BATTERY;
  const int batX = SCREEN_W - 2 - bat.w;
  const int wifiX = batX - 5 - ICON_WIFI.w;
  drawIcon(d, bat, batX, 4, uiStatus.batteryPct);
  drawIcon(d, ICON_WIFI, wifiX, 4, uiStatus.wifiBars);
}
