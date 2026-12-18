#include "ui/header.h"
#include "ui/status.h"
#include "ui/layout.h"
#include "drivers/display.h"
#include "ui/icons.h"
#include <string.h>

static constexpr int TEXT_Y = (HEADER_H - FONT_H) / 2;   // centre the text in the band
static constexpr int BACK_GAP = 4;                         // px between "<" and the title

void drawHeaderTitle(const char *pageName)
{
  auto &d = display();
  d.setTextSize(1);
  d.setTextColor(SSD1306_WHITE);
  d.setTextWrap(false);
  d.setCursor((SCREEN_W - textWidth(pageName)) / 2, (HEADER_H - FONT_INK_H + 1) / 2);   // rounds down-screen
  d.print(pageName);
}

void drawHeader(const char *pageName, bool canGoBack)
{
  auto &d = display();

  // Status icons on the right.
  const Icon &bat = uiStatus.charging ? ICON_BATTERY_CHARGING : ICON_BATTERY;
  const int batX = SCREEN_W - 2 - bat.w;
  const int wifiX = batX - 5 - ICON_WIFI.w;
  drawIcon(d, bat, batX, 4, uiStatus.batteryPct);
  drawIcon(d, ICON_WIFI, wifiX, 4, uiStatus.wifiBars);

  // Back marker flush to the left edge.
  int left = 0;
  if (canGoBack)
  {
    drawIcon(d, ICON_BACK, 0, TEXT_Y);
    left = ICON_BACK.w + BACK_GAP;
  }

  // Title: cut short with a trailing "." if it would run into the Wi-Fi icon. The last glyph's
  // trailing space plus 1 px keeps a gap before the icon.
  const int maxChars = (wifiX - 1 - left) / FONT_W;
  const int len = strlen(pageName);

  d.setTextSize(1);
  d.setTextColor(SSD1306_WHITE);
  d.setTextWrap(false);
  d.setCursor(left, TEXT_Y);
  if (len <= maxChars)
    d.print(pageName);
  else
  {
    if (maxChars > 1)
      d.write((const uint8_t *)pageName, maxChars - 1);
    d.print('.');
  }
}
