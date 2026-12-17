#include <Arduino.h>
#include <string.h>
#include "ui/pages/menu_page.h"
#include "ui/ui.h"
#include "drivers/display.h"
#include "ui/anim/anim.h"

struct Item
{
  const char *label;
  const Icon *icon;
  const Page *target;   // page to open on centre press (null = not built yet)
};

// To add a menu entry: pick an icon from ui/icons.h and add a line.
static const Item ITEMS[] = {
  {"Lights",   &ICON_LIGHTS,   nullptr},
  {"Scenes",   &ICON_SCENES,   nullptr},
  {"Settings", &ICON_SETTINGS, nullptr},
};
static constexpr int ITEM_COUNT = sizeof(ITEMS) / sizeof(ITEMS[0]);

// Layout. Body is 48 px: 32 px icon, 4 px gap, 8 px label.
static constexpr int ICON_SIZE = 32;
static constexpr int ICON_X    = (SCREEN_W - ICON_SIZE) / 2;
static constexpr int ICON_Y    = BODY_Y + 1;
static constexpr int LABEL_Y   = ICON_Y + ICON_SIZE + 4;
static constexpr int CHAR_W    = 6;                 // size-1 font

// Switching items: the old one disappears and the new one glides the last few pixels into place.
static constexpr int SLIDE_PX = 18;
static constexpr uint16_t SLIDE_MS = 160;

// Chevrons either side of the icon; the one whose button was pressed pops.
static constexpr int ARROW_GAP = 15;                // px between the icon and each arrow
static constexpr int ARROW_POP = 307;               // peak scale, 8.8 (256 = 1x, 307 = 1.2x)

static int sel = 0;
static Anim itemAnim;                               // icon and label move together
static Anim leftArrow, rightArrow;

static void draw()
{
  auto &d = display();
  const Item &it = ITEMS[sel];
  drawIconAnim(d, *it.icon, ICON_X, ICON_Y, itemAnim);
  drawTextAnim(d, it.label, (SCREEN_W - (int)strlen(it.label) * CHAR_W) / 2, LABEL_Y, itemAnim);

  const int arrowY = ICON_Y + (ICON_SIZE - ICON_CHEVRON_LEFT.h) / 2;
  drawIconAnim(d, ICON_CHEVRON_LEFT, ICON_X - ARROW_GAP - ICON_CHEVRON_LEFT.w, arrowY, leftArrow);
  drawIconAnim(d, ICON_CHEVRON_RIGHT, ICON_X + ICON_SIZE + ARROW_GAP, arrowY, rightArrow);
}

static void step(int dir)                           // +1 = next (item moves left), -1 = previous
{
  sel = (sel + ITEM_COUNT + dir) % ITEM_COUNT;      // wraps around
  itemAnim.slideIn(dir > 0 ? ANIM_LEFT : ANIM_RIGHT, SLIDE_PX, SLIDE_MS);
  (dir > 0 ? rightArrow : leftArrow).bump(ARROW_POP);
}

static void onEnter() { itemAnim.pop(); }

static void onButton(Button b)
{
  switch (b)
  {
    case BTN_LEFT:   step(-1); break;
    case BTN_RIGHT:  step(+1); break;
    case BTN_CENTRE:
      if (ITEMS[sel].target)
        uiPush(ITEMS[sel].target);
      else
        Serial.printf("Open: %s (no page yet)\n", ITEMS[sel].label);
      break;
    default: break;
  }
}

const Page menuPage = {"Menu", draw, onButton, onEnter};
