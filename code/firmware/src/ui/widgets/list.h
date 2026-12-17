#pragma once
#include "drivers/buttons.h"
#include "ui/page.h"
#include "ui/icons.h"
#include "ui/anim/tween.h"
#include "ui/widgets/widget.h"

// Vertical menu list. Up/Down moves the highlight (stops at the ends unless `wrap` is set,
// scrolls when there are more entries than fit), Centre activates the highlighted entry.
//
//   static void onAbout() { ... }
//   static const ListItem ITEMS[] = {
//     {"Wi-Fi", &wifiPage, nullptr, &ICON_SM_WIFI},   // opens a page: shows ">" on the right
//     {"About", nullptr,   onAbout, &ICON_SM_INFO},   // runs an action: no arrow
//   };
//   static List list = {ITEMS, ITEM_COUNT(ITEMS)};         // stops at the ends
//   static List list = {ITEMS, ITEM_COUNT(ITEMS), true};   // wraps around
//
//   draw():     listDraw(list);
//   onButton(): listHandle(list, b);
//   onEnter():  listReset(list);             // optional: start at the top each visit
//
// Icons are all-or-nothing: if the first item has an icon, the list reserves icon space for
// every row (give every item one); if it doesn't, no icon space is reserved and any icons are
// ignored. Icons should be at most 10 px tall (see the 8 x 8 ICON_SM_* set). Draws inside the
// page body only.

struct ListItem
{
  const char *label;
  const Page *target = nullptr;       // page to push on Centre (optional); shows ">" on the right
  void (*onSelect)() = nullptr;       // called on Centre if there is no target (optional)
  const Icon *icon = nullptr;         // small icon in front of the label (optional, see above)
};

struct List
{
  const ListItem *items;
  int count;
  bool wrap = false;                  // true: Up on the first entry jumps to the last (and vice versa)
  int sel = 0;                        // highlighted entry
  int top = 0;                        // first visible entry (managed by the widget)
  Tween barY;                         // animated highlight position, px from the top of the list
  Tween scrollY;                      // animated scroll offset, px
};

void listReset(List &l);                    // back to the first entry, no animation
void listDraw(List &l);
bool listHandle(List &l, Button b);         // true if the button was used (Up/Down/Centre)
