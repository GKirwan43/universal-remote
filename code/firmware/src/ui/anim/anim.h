#pragma once
#include <Adafruit_GFX.h>
#include "ui/anim/tween.h"
#include "ui/icons.h"

// Animation = a transform (x/y offset + scale) that tweens drive and a draw call applies.
// Any object can carry an Anim; presets just set up its tweens:
//
//   static Anim a;
//   a.slideIn(ANIM_LEFT);                  // in onButton / onEnter
//   drawIconAnim(d, ICON_FOO, x, y, a);    // in draw()
//
// The UI redraws at ~30 fps only while something drawn through here is still moving.

enum AnimDir : uint8_t { ANIM_LEFT, ANIM_RIGHT, ANIM_UP, ANIM_DOWN };   // direction of motion

constexpr int ANIM_ONE = 256;     // scale 1.0 (8.8 fixed point)

struct Anim
{
  Tween x, y, s;                  // offset in px, scale in 8.8

  Anim() { s.set(ANIM_ONE); }

  int dx() const { return x.value(); }
  int dy() const { return y.value(); }
  int scale() const { return s.value(); }
  bool active() const { return x.active() || y.active() || s.active(); }

  void slideIn(AnimDir moving, int dist = 64, uint16_t ms = 180);    // starts offset, lands at 0
  void pop(uint16_t ms = 240);                                       // scale 0 -> 1 with overshoot
  void bump(int peak = 358, uint16_t ms = 200);                      // scale 1 -> peak -> 1, a press "pop"
};

// Draw through an Anim. Output is clipped to the page body so slides never touch the header.
// Icons up to 32x32 get the full transform; larger ones only get the offset.
void drawIconAnim(Adafruit_GFX &g, const Icon &icon, int x, int y, const Anim &a, int value = 0);
// Size-1 text, (x, y) = top-left, up to 32 chars.
void drawTextAnim(Adafruit_GFX &g, const char *text, int x, int y, const Anim &a);

// Frame loop support: true if the last draw included anything still animating.
void animFrameBegin();
bool animFrameActive();
void animRequestFrame();             // for widgets with their own tweens: ask for another redraw
// One redraw after `ms` (a clock ticking, waiting on the network) without running at 30 fps.
// Asked for again on each draw that still needs it; the earliest request wins.
void animRequestFrameIn(uint32_t ms);
bool animWakeDue();                  // a requested redraw time has come
