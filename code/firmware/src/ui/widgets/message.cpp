#include "ui/widgets/message.h"
#include "ui/layout.h"
#include "drivers/display.h"

void messageDraw(const String &text)
{
  constexpr int COLS = SCREEN_W / FONT_W, LINE_H = FONT_H + 2, MAX_LINES = BODY_H / LINE_H;
  String lines[MAX_LINES];
  int n = 0, i = 0;
  while (i < (int)text.length() && n < MAX_LINES)
  {
    int end = min((int)text.length(), i + COLS);
    if (end < (int)text.length())
    {
      const int sp = text.lastIndexOf(' ', end);
      if (sp > i)
        end = sp;
    }
    lines[n++] = text.substring(i, end);
    i = end;
    while (i < (int)text.length() && text[i] == ' ')
      i++;
  }
  auto &d = display();
  d.setTextSize(1);
  d.setTextColor(SSD1306_WHITE);
  d.setTextWrap(false);
  int y = BODY_Y + (BODY_H - (n * LINE_H - 2)) / 2;
  for (int k = 0; k < n; k++, y += LINE_H)
  {
    d.setCursor((SCREEN_W - textWidth(lines[k].c_str())) / 2, y);
    d.print(lines[k]);
  }
}
