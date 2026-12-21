#include "ui/widgets/info.h"
#include "ui/layout.h"
#include "ui/text.h"
#include "drivers/display.h"

static constexpr int ROW_H     = 10;                              // 3 rows + button fit the 48 px body
static constexpr int TEXT_X    = 6;
static constexpr int TEXT_DY   = (ROW_H - FONT_H) / 2;
static constexpr int MAX_CHARS = (SCREEN_W - TEXT_X) / FONT_W;   // 20
static constexpr int ROW_H_ALONE = 12;                           // rows without a button: there is room to spare

void infoDraw(const InfoRow *rows, int count, const char *button)
{
  const int rowH = button ? ROW_H : ROW_H_ALONE;
  const int blockH = (count - 1) * rowH + FONT_INK_H;
  const int top = button ? BODY_Y + TEXT_DY : max(BODY_CY - blockH / 2, BODY_Y + 1);
  for (int i = 0; i < count; i++)
  {
    // The colon is a dot in the middle of its cell: pulled 1 px in, and no space after it, or the gap looks huge.
    const int labelLen = strlen(rows[i].label);
    const int y = top + i * rowH, colonX = TEXT_X + labelLen * FONT_W - 1;
    const int maxChars = MAX_CHARS - labelLen - 1;
    String v = rows[i].value();
    if ((int)v.length() > maxChars)
      v = v.substring(0, maxChars - 1) + ".";
    printText(rows[i].label, TEXT_X, y);
    printText(":", colonX, y);
    printText(v.c_str(), colonX + FONT_W + 1, y);
  }

  if (!button)
    return;
  display().fillRoundRect(3, INFO_BUTTON_Y, SCREEN_W - 6, INFO_BUTTON_H, 3, SSD1306_WHITE);
  printCentred(button, INFO_BUTTON_Y + (INFO_BUTTON_H - FONT_H) / 2 + 1, SSD1306_BLACK);
}
