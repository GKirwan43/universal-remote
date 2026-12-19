#include "ui/widgets/marquee.h"
#include "ui/layout.h"

static constexpr uint32_t PAUSE_MS = 1500;   // each rest, long enough to read the start (or end)
static constexpr uint32_t STEP_MS = 50;      // per pixel moved: 20 px a second
static constexpr int GAP_CHARS = 4;          // Loop modes: spaces between the end and the start coming round

// The two phases of a scroll. Each returns the offset in px and sets `nextMs` to how long until
// it next changes (the redraw to ask for).
static int resting(uint32_t left, int off, uint32_t &nextMs)   // `left` ms of the rest to go
{
  nextMs = left;
  return off;
}
static int moving(uint32_t t, uint32_t &nextMs)                // `t` ms since it started moving
{
  nextMs = STEP_MS - t % STEP_MS;
  return t / STEP_MS;
}

// How far the text is scrolled `t` ms after it was first shown. `overflow` = px hidden at the
// far end (Bounce); `lapPx` = text plus gap (Loop modes).
static int offsetAt(MarqueeMode mode, uint32_t t, int overflow, int lapPx, uint32_t &nextMs)
{
  const uint32_t lapMs = lapPx * STEP_MS;
  switch (mode)
  {
    case MarqueeMode::Loop:
      if (t < PAUSE_MS)
        return resting(PAUSE_MS - t, 0, nextMs);     // only before the first lap
      return moving((t - PAUSE_MS) % lapMs, nextMs);

    case MarqueeMode::LoopPause:
      t %= PAUSE_MS + lapMs;
      if (t < PAUSE_MS)
        return resting(PAUSE_MS - t, 0, nextMs);     // before every lap
      return moving(t - PAUSE_MS, nextMs);

    case MarqueeMode::Bounce:
    default:
    {
      const uint32_t travelMs = overflow * STEP_MS;
      t %= 2 * (PAUSE_MS + travelMs);
      if (t < PAUSE_MS)
        return resting(PAUSE_MS - t, 0, nextMs);     // at the start
      t -= PAUSE_MS;
      if (t < travelMs)
        return moving(t, nextMs);                    // out to the end
      t -= travelMs;
      if (t < PAUSE_MS)
        return resting(PAUSE_MS - t, overflow, nextMs);   // at the end
      return overflow - moving(t - PAUSE_MS, nextMs);     // back to the start
    }
  }
}

void marqueeReset(Marquee &m) { m.text = ""; }

void marqueeDraw(Adafruit_GFX &g, Marquee &m, const String &text, int x, int y, int w, bool centre,
                 const Anim *a)
{
  if (text != m.text)
  {
    m.text = text;
    m.since = millis();
  }

  // What to print into the line canvas, where, and how far into it the box starts.
  String shown = text;
  int cx = 0, shift = 0;
  const int tw = textWidth(text.c_str());
  if (tw <= w)
    cx = centre ? (w - tw) / 2 : 0;
  else
  {
    // Loop modes scroll along the text twice with a gap between, and restart once one lap has
    // gone by: the second copy is then exactly where the first one started.
    String source = text;
    if (m.mode != MarqueeMode::Bounce)
    {
      for (int i = 0; i < GAP_CHARS; i++)
        source += ' ';
      source += text;
    }
    uint32_t nextMs;
    const int off = offsetAt(m.mode, millis() - m.since, tw - w,
                             (text.length() + GAP_CHARS) * FONT_W, nextMs);
    animRequestFrameIn(nextMs);

    // Only the characters that can be in view: whole ones, plus one each side cut by the box.
    const int first = off / FONT_W;
    shown = source.substring(first, first + w / FONT_W + 2);
    shift = off % FONT_W;
  }

  static GFXcanvas1 line(SCREEN_W + FONT_W, FONT_H);   // a box is at most the screen, plus `shift`
  line.fillScreen(0);
  line.setTextSize(1);
  line.setTextColor(1);
  line.setTextWrap(false);
  line.setCursor(cx, 0);
  line.print(shown);

  if (a && a->active())
    animRequestFrame();
  const int dx = a ? a->dx() : 0, dy = a ? a->dy() : 0;
  for (int j = 0; j < FONT_H; j++)
  {
    const int py = y + dy + j;
    if (py < BODY_Y || py >= SCREEN_H)
      continue;
    for (int i = 0; i < w; i++)
    {
      const int px = x + dx + i;
      if (px < x || px >= x + w || px < 0 || px >= SCREEN_W)
        continue;
      if (line.getPixel(i + shift, j))
        g.drawPixel(px, py, 1);
    }
  }
}
