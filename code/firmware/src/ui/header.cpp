#include "ui/header.h"
#include "ui/status.h"
#include "ui/layout.h"
#include "ui/text.h"
#include "drivers/display.h"
#include "ui/icons.h"
#include <string.h>

static constexpr int TEXT_Y = (HEADER_H - FONT_H) / 2;   // centre the text in the band

void drawHeaderTitle(const char *pageName)
{
  printCentred(pageName, (HEADER_H - FONT_INK_H + 1) / 2);   // rounds down-screen
}

void drawBackIcon(const Icon &icon) { drawIcon(display(), icon, 0, TEXT_Y); }

void drawHeader(const char *pageName, const Icon *backIcon, bool status)
{
  auto &d = display();

  int right = SCREEN_W;                     // where the title has to end
  if (status)
  {
    const Icon &bat = uiStatus.charging ? ICON_BATTERY_CHARGING : ICON_BATTERY;
    const int batX = SCREEN_W - 2 - bat.w;
    right = batX - 5 - ICON_WIFI.w;
    drawIcon(d, bat, batX, 4, uiStatus.batteryPct);
    drawIcon(d, ICON_WIFI, right, 4, uiStatus.wifiBars);
  }

  int left = 0;
  if (backIcon)
  {
    drawBackIcon(*backIcon);
    left = HEADER_TEXT_X;
  }

  // Title: cut short with a trailing "." if it doesn't fit. The last glyph's
  // trailing space plus 1 px keeps a gap before the icon.
  const int maxChars = (right - 1 - left) / FONT_W;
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
