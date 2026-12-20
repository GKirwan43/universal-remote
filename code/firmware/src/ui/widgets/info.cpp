#include "ui/widgets/info.h"
#include "ui/layout.h"
#include "ui/text.h"
#include "drivers/display.h"

static constexpr int ROW_H     = 10;                              // 3 rows + button fit the 48 px body
static constexpr int TEXT_X    = 6;
static constexpr int TEXT_DY   = (ROW_H - FONT_H) / 2;
static constexpr int MAX_CHARS = (SCREEN_W - TEXT_X) / FONT_W;   // 20
static constexpr int BTN_H     = FONT_H + 6;
static constexpr int BTN_Y     = BODY_Y + BODY_H - BTN_H - 2;     // near the bottom of the body

void infoDraw(const InfoRow *rows, int count, const char *button)
{
  for (int i = 0; i < count; i++)
  {
    String t = String(rows[i].label) + ": " + rows[i].value();
    if ((int)t.length() > MAX_CHARS)
      t = t.substring(0, MAX_CHARS - 1) + ".";
    printText(t.c_str(), TEXT_X, BODY_Y + i * ROW_H + TEXT_DY);
  }

  if (!button)
    return;
  display().fillRoundRect(3, BTN_Y, SCREEN_W - 6, BTN_H, 3, SSD1306_WHITE);
  printCentred(button, BTN_Y + (BTN_H - FONT_H) / 2 + 1, SSD1306_BLACK);
}
