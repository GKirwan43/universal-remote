#include "ui/text.h"
#include "ui/layout.h"
#include "drivers/display.h"

void printText(const char *s, int x, int y, uint16_t color, int size)
{
  auto &d = display();
  d.setTextSize(size);
  d.setTextWrap(false);
  d.setTextColor(color);
  d.setCursor(x, y);
  d.print(s);
}

void printCentred(const char *s, int y, uint16_t color, int size)
{
  printText(s, (SCREEN_W - textWidth(s) * size) / 2, y, color, size);
}
