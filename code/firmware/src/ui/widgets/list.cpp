#include <Arduino.h>
#include "ui/widgets/list.h"
#include "ui/layout.h"
#include "drivers/display.h"
#include "ui/anim/anim.h"

// Layout: 4 rows of 12 px fill the 48 px body. A 1 px scroll thumb sits on the right edge.
static constexpr int ROW_H     = 12;
static constexpr int ROWS      = BODY_H / ROW_H;
static constexpr int LIST_W    = SCREEN_W - 3;             // highlight bar width (leaves room for the thumb)
static constexpr int ICON_X    = 3;
static constexpr int TEXT_X    = 6;                        // text start without icons
static constexpr int TEXT_X_IC = 16;                       // text start with icons
static constexpr int TEXT_DY   = (ROW_H - FONT_H) / 2;     // centre the font in the row
static constexpr int ARROW_H   = 7;                        // ">" for items that open a page
static constexpr int ARROW_X   = LIST_W - 7;

static constexpr uint16_t MOVE_MS = 150;

static GFXcanvas1 &canvas()                   // list is rendered here, then copied into the body
{
  static GFXcanvas1 c(SCREEN_W, BODY_H);
  return c;
}

void listReset(List &l)
{
  l.sel = 0;
  l.top = 0;
  l.barY.set(0);
  l.scrollY.set(0);
}

// Scroll the window if the selection left it, then glide the highlight and the scroll to their targets.
static void moveTo(List &l)
{
  if (l.sel < l.top)
    l.top = l.sel;
  else if (l.sel >= l.top + ROWS)
    l.top = l.sel - ROWS + 1;
  l.barY.run(l.barY.value(), l.sel * ROW_H, MOVE_MS, easeOut);
  l.scrollY.run(l.scrollY.value(), l.top * ROW_H, MOVE_MS, easeOut);
}

// Small ">" (4 x ARROW_H), shown on rows that open another page.
static void drawArrow(Adafruit_GFX &g, int x, int y)
{
  g.drawLine(x, y, x + 3, y + 3, 1);
  g.drawLine(x + 3, y + 3, x, y + ARROW_H - 1, 1);
}

void listDraw(List &l)
{
  if (l.count <= 0)
    return;
  if (l.barY.active() || l.scrollY.active())
    animRequestFrame();

  const int scroll = l.scrollY.value();
  const int barTop = l.barY.value() - scroll;       // highlight y inside the body

  GFXcanvas1 &c = canvas();
  c.fillScreen(0);
  c.setTextSize(1);
  c.setTextColor(1);
  c.setTextWrap(false);
  const bool hasIcons = l.items[0].icon != nullptr;

  // Draw every visible row normally (white on black), then invert the highlight rectangle.
  // That gives black-on-white text, icons and arrows without icons needing a colour parameter,
  // and the rectangle can sit at any pixel row while it glides.
  const int first = scroll / ROW_H;
  for (int i = first; i < l.count && i <= first + ROWS; i++)
  {
    const ListItem &it = l.items[i];
    const int y = i * ROW_H - scroll;
    if (hasIcons && it.icon)
      drawIcon(c, *it.icon, ICON_X, y + (ROW_H - it.icon->h) / 2);
    c.setCursor(hasIcons ? TEXT_X_IC : TEXT_X, y + TEXT_DY);
    c.print(it.label);
    if (it.target)
      drawArrow(c, ARROW_X, y + (ROW_H - ARROW_H) / 2);
  }

  for (int yy = max(0, barTop); yy < min(BODY_H, barTop + ROW_H); yy++)
    for (int xx = 0; xx < LIST_W; xx++)
      c.drawPixel(xx, yy, !c.getPixel(xx, yy));
  // Rounded highlight: knock out the four corner pixels.
  c.drawPixel(0, barTop, 0);
  c.drawPixel(LIST_W - 1, barTop, 0);
  c.drawPixel(0, barTop + ROW_H - 1, 0);
  c.drawPixel(LIST_W - 1, barTop + ROW_H - 1, 0);

  // Scroll thumb only (no track), 1 px wide, when the list doesn't fit.
  if (l.count > ROWS)
  {
    const int thumbH = max(4, BODY_H * ROWS / l.count);
    const int thumbY = (BODY_H - thumbH) * scroll / ((l.count - ROWS) * ROW_H);
    c.drawFastVLine(SCREEN_W - 1, thumbY, thumbH, 1);
  }

  // Copy into the display body (lit pixels only; the header is untouched).
  display().drawBitmap(0, BODY_Y, c.getBuffer(), SCREEN_W, BODY_H, SSD1306_WHITE);
}

bool listHandle(List &l, Button b)
{
  if (l.count <= 0)
    return false;
  switch (b)
  {
    case BTN_UP:
      if (l.sel > 0)
        l.sel--;
      else if (l.wrap)
        l.sel = l.count - 1;
      moveTo(l);
      return true;
    case BTN_DOWN:
      if (l.sel < l.count - 1)
        l.sel++;
      else if (l.wrap)
        l.sel = 0;
      moveTo(l);
      return true;
    case BTN_CENTRE:
    {
      const ListItem &it = l.items[l.sel];
      widgetActivate(it.label, it.target, it.onSelect);
      return true;
    }
    default:
      return false;
  }
}
