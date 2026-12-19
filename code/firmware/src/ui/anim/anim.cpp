#include <string.h>
#include "ui/anim/anim.h"
#include "ui/layout.h"

static bool frameActive = false;
static bool wakeSet = false;
static uint32_t wakeAt = 0;

void animFrameBegin()
{
  frameActive = false;
  wakeSet = false;
}
bool animFrameActive() { return frameActive; }
void animRequestFrame() { frameActive = true; }

void animRequestFrameIn(uint32_t ms)
{
  const uint32_t at = millis() + ms;
  if (!wakeSet || (int32_t)(at - wakeAt) < 0)   // keep the earliest
    wakeAt = at;
  wakeSet = true;
}
bool animWakeDue() { return wakeSet && (int32_t)(millis() - wakeAt) >= 0; }

// ---- presets ----

void Anim::slideIn(AnimDir moving, int dist, uint16_t ms)
{
  const bool horizontal = (moving == ANIM_LEFT || moving == ANIM_RIGHT);
  const int dir = (moving == ANIM_LEFT || moving == ANIM_UP) ? -1 : 1;
  Tween &axis = horizontal ? x : y;
  Tween &other = horizontal ? y : x;

  s.set(ANIM_ONE);
  other.set(0);
  axis.run(-dir * dist, 0, ms, easeOut);   // starts behind the motion, lands at 0
}

void Anim::pop(uint16_t ms)
{
  x.set(0); y.set(0);
  s.run(0, ANIM_ONE, ms, easeOutBack);
}

void Anim::bump(int peak, uint16_t ms)
{
  x.set(0); y.set(0);
  s.run(ANIM_ONE, peak, ms, easeBump);
}

// ---- drawing ----

// Nearest-neighbour blit of a 1-bit source (MSB-first rows) with the Anim transform,
// scaled about its centre and clipped to the body. Set pixels only; black stays transparent.
static void blit(Adafruit_GFX &g, const uint8_t *buf, int stride, int sw, int sh,
                 int x, int y, const Anim &a)
{
  const int s = a.scale();
  const int dw = (sw * s) >> 8, dh = (sh * s) >> 8;
  if (dw <= 0 || dh <= 0)
    return;
  const int ox = x + a.dx() + (sw - dw) / 2;
  const int oy = y + a.dy() + (sh - dh) / 2;

  for (int j = 0; j < dh; j++)
  {
    const int py = oy + j;
    if (py < BODY_Y || py >= SCREEN_H)
      continue;
    const uint8_t *row = buf + (j * sh / dh) * stride;
    for (int i = 0; i < dw; i++)
    {
      const int px = ox + i;
      if (px < 0 || px >= SCREEN_W)
        continue;
      const int sx = i * sw / dw;
      if (row[sx >> 3] & (0x80 >> (sx & 7)))
        g.drawPixel(px, py, 1);
    }
  }
}

void drawIconAnim(Adafruit_GFX &g, const Icon &icon, int x, int y, const Anim &a, int value)
{
  if (a.active())
    frameActive = true;

  if (icon.w > 32 || icon.h > 32)
  {
    drawIcon(g, icon, x + a.dx(), y + a.dy(), value);
    return;
  }
  static GFXcanvas1 scratch(32, 32);
  scratch.fillScreen(0);
  drawIcon(scratch, icon, 0, 0, value);
  blit(g, scratch.getBuffer(), (32 + 7) / 8, icon.w, icon.h, x, y, a);
}

void drawTextAnim(Adafruit_GFX &g, const char *text, int x, int y, const Anim &a)
{
  if (a.active())
    frameActive = true;

  static GFXcanvas1 scratch(32 * 6, 8);
  const int w = min((int)strlen(text), 32) * 6;
  if (w == 0)
    return;
  scratch.fillScreen(0);
  scratch.setTextSize(1);
  scratch.setTextColor(1);
  scratch.setTextWrap(false);
  scratch.setCursor(0, 0);
  scratch.print(text);
  blit(g, scratch.getBuffer(), (32 * 6 + 7) / 8, w, 8, x, y, a);
}
