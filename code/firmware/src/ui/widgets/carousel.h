#pragma once
#include "drivers/buttons.h"
#include "ui/page.h"
#include "ui/icons.h"
#include "ui/anim/anim.h"
#include "ui/widgets/widget.h"

// Horizontal carousel: one big icon with its name underneath and chevrons on either side.
// Left/Right changes item (the new one slides in, the pressed chevron pops), Centre activates it.
// Stops at the ends unless `wrap` is set; without wrap, a chevron is hidden when there is
// nothing further that way.
//
//   static const CarouselItem ITEMS[] = {
//     {"Lights",   &ICON_LIGHTS,   &lightsPage},     // Centre opens the page
//     {"Settings", &ICON_SETTINGS, nullptr, onFoo},  // Centre calls onFoo
//   };
//   static Carousel car = {ITEMS, ITEM_COUNT(ITEMS), true};   // true = wrap
//
//   draw():     carouselDraw(car);
//   onButton(): carouselHandle(car, b);
//   onEnter():  carouselEnter(car);          // plays the entrance pop
//
// Icons are 32 x 32 (the menu icon set). Draws inside the page body only.

struct CarouselItem
{
  const char *label;
  const Icon *icon;
  const Page *target = nullptr;       // page to push on Centre (optional)
  void (*onSelect)() = nullptr;       // called on Centre if there is no target (optional)
};

struct Carousel
{
  const CarouselItem *items;
  int count;
  bool wrap = false;                  // true: Right on the last item goes to the first (and vice versa)
  int sel = 0;
  Anim itemAnim;                      // icon and label move together
  Anim leftArrow, rightArrow;
};

void carouselEnter(Carousel &c);                // entrance pop; call from the page's onEnter
void carouselDraw(Carousel &c);
bool carouselHandle(Carousel &c, Button b);     // true if the button was used (Left/Right/Centre)
