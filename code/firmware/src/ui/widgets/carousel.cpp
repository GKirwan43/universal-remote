#include <string.h>
#include "ui/widgets/carousel.h"
#include "ui/layout.h"
#include "drivers/display.h"

// Layout: 32 px icon, 3 px gap, 7 px label. Too tall to centre on BODY_CY: as high as the blue area goes.
static constexpr int ICON_SIZE = 32;
static constexpr int ICON_X    = (SCREEN_W - ICON_SIZE) / 2;
static constexpr int ICON_Y    = BODY_Y;
static constexpr int LABEL_Y   = ICON_Y + ICON_SIZE + 3;

// Switching items: the old one disappears and the new one glides the last few pixels into place.
static constexpr int SLIDE_PX = 18;
static constexpr uint16_t SLIDE_MS = 160;

// Chevrons either side of the icon; the one whose button was pressed pops.
static constexpr int ARROW_GAP = 15;                // px between the icon and each arrow
static constexpr int ARROW_POP = 307;               // peak scale, 8.8 (256 = 1x, 307 = 1.2x)

void carouselEnter(Carousel &c) { c.itemAnim.pop(); }

void carouselDraw(Carousel &c)
{
  if (c.count <= 0)
    return;
  auto &d = display();
  const CarouselItem &it = c.items[c.sel];
  drawIconAnim(d, *it.icon, ICON_X, ICON_Y, c.itemAnim);
  drawTextAnim(d, it.label, (SCREEN_W - (int)strlen(it.label) * FONT_W) / 2, LABEL_Y, c.itemAnim);

  const bool canLeft  = c.wrap || c.sel > 0;
  const bool canRight = c.wrap || c.sel < c.count - 1;
  const int arrowY = ICON_Y + (ICON_SIZE - ICON_CHEVRON_LEFT.h) / 2;
  if (canLeft)
    drawIconAnim(d, ICON_CHEVRON_LEFT, ICON_X - ARROW_GAP - ICON_CHEVRON_LEFT.w, arrowY, c.leftArrow);
  if (canRight)
    drawIconAnim(d, ICON_CHEVRON_RIGHT, ICON_X + ICON_SIZE + ARROW_GAP, arrowY, c.rightArrow);
}

static void step(Carousel &c, int dir)              // +1 = next (item moves left), -1 = previous
{
  int next = c.sel + dir;
  if (next < 0 || next >= c.count)
  {
    if (!c.wrap)
      return;
    next = (next + c.count) % c.count;
  }
  c.sel = next;
  c.itemAnim.slideIn(dir > 0 ? ANIM_LEFT : ANIM_RIGHT, SLIDE_PX, SLIDE_MS);
  (dir > 0 ? c.rightArrow : c.leftArrow).bump(ARROW_POP);
}

bool carouselHandle(Carousel &c, Button b)
{
  if (c.count <= 0)
    return false;
  switch (b)
  {
    case BTN_LEFT:   step(c, -1); return true;
    case BTN_RIGHT:  step(c, +1); return true;
    case BTN_CENTRE:
    {
      const CarouselItem &it = c.items[c.sel];
      widgetActivate(it.label, it.target, it.onSelect);
      return true;
    }
    default:
      return false;
  }
}
