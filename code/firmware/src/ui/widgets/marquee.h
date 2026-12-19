#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include "ui/anim/anim.h"

// One line of text in a box `w` px wide. Text that fits is drawn as-is (centred if asked);
// longer text scrolls, in one of three ways:
//
//   Bounce     rests at its start, scrolls left until its end shows, rests, scrolls back, repeats.
//   Loop       rests once at its start, then scrolls left without stopping, the start coming
//              round again after a gap.
//   LoopPause  like Loop, but rests each time the start comes back to where it began.
//
//   static Marquee title;                                  // Bounce
//   static Marquee ticker = {MarqueeMode::Loop};
//
//   draw():     marqueeDraw(display(), title, track, 0, y, SCREEN_W, true);
//   onEnter():  marqueeReset(title);            // optional: start from the beginning each visit
//
// The scroll also restarts whenever the text changes. While text scrolls it asks for its own
// redraws (animRequestFrameIn), so nothing else needs to. `a` moves the text (offset only; for
// slides). Size-1 font, (x, y) = top-left of the box. Draws inside the box and the page body only.

enum class MarqueeMode : uint8_t { Bounce, Loop, LoopPause };

struct Marquee
{
  MarqueeMode mode = MarqueeMode::Bounce;
  String text;                        // what is shown, to notice when it changes
  uint32_t since = 0;                 // millis() when it was first shown
};

void marqueeReset(Marquee &m);
void marqueeDraw(Adafruit_GFX &g, Marquee &m, const String &text, int x, int y, int w,
                 bool centre = false, const Anim *a = nullptr);
