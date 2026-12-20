// ---- marquee (ui/widgets/marquee): one line in a box; text too long for it scrolls.
// Bounce: to its end and back. Loop: round and round. LoopPause: round, resting at the start each lap.
const MarqueeMode = { Bounce: "bounce", Loop: "loop", LoopPause: "loopPause" };
const MQ_PAUSE_MS = 1500, MQ_STEP_MS = 50, MQ_GAP_CHARS = 4;
const mqLine = new Gfx(SCREEN_W + FONT_W, FONT_H);
const makeMarquee = (mode = MarqueeMode.Bounce) => ({ mode, text: "", since: 0 });
const marqueeReset = m => { m.text = ""; };

const mqResting = (left, off) => ({ off, nextMs: left });
const mqMoving = t => ({ off: idiv(t, MQ_STEP_MS), nextMs: MQ_STEP_MS - t % MQ_STEP_MS });

// Scroll offset `t` ms after the text was first shown, and ms until it next moves.
function mqOffsetAt(mode, t, overflow, lapPx) {
  const lapMs = lapPx * MQ_STEP_MS;
  if (mode === MarqueeMode.Loop) {
    if (t < MQ_PAUSE_MS) return mqResting(MQ_PAUSE_MS - t, 0);   // only before the first lap
    return mqMoving((t - MQ_PAUSE_MS) % lapMs);
  }
  if (mode === MarqueeMode.LoopPause) {
    t %= MQ_PAUSE_MS + lapMs;
    if (t < MQ_PAUSE_MS) return mqResting(MQ_PAUSE_MS - t, 0);   // before every lap
    return mqMoving(t - MQ_PAUSE_MS);
  }
  const travelMs = overflow * MQ_STEP_MS;                        // Bounce
  t %= 2 * (MQ_PAUSE_MS + travelMs);
  if (t < MQ_PAUSE_MS) return mqResting(MQ_PAUSE_MS - t, 0);
  t -= MQ_PAUSE_MS;
  if (t < travelMs) return mqMoving(t);
  t -= travelMs;
  if (t < MQ_PAUSE_MS) return mqResting(MQ_PAUSE_MS - t, overflow);
  const back = mqMoving(t - MQ_PAUSE_MS);
  return { off: overflow - back.off, nextMs: back.nextMs };
}

function marqueeDraw(g, m, text, x, y, w, centre = false, a = null) {
  if (text !== m.text) { m.text = text; m.since = millis(); }
  let shown = text, cx = 0, shift = 0;
  const tw = textWidth(text);
  if (tw <= w) cx = centre ? idiv(w - tw, 2) : 0;
  else {
    const source = m.mode !== MarqueeMode.Bounce ? text + " ".repeat(MQ_GAP_CHARS) + text : text;
    const { off, nextMs } = mqOffsetAt(m.mode, millis() - m.since, tw - w, (text.length + MQ_GAP_CHARS) * FONT_W);
    animRequestFrameIn(nextMs);
    const first = idiv(off, FONT_W);
    shown = source.substring(first, first + idiv(w, FONT_W) + 2);
    shift = off % FONT_W;
  }
  const c = mqLine;
  c.fillScreen(0);
  c.setTextColor(1);
  c.setCursor(cx, 0);
  c.print(shown);
  if (a && a.active()) animRequestFrame();
  const dx = a ? a.dx() : 0, dy = a ? a.dy() : 0;
  for (let j = 0; j < FONT_H; j++) {
    const py = y + dy + j;
    if (py < BODY_Y || py >= SCREEN_H) continue;
    for (let i = 0; i < w; i++) {
      const px = x + dx + i;
      if (px < x || px >= x + w || px < 0 || px >= SCREEN_W) continue;
      if (c.getPixel(i + shift, j)) g.drawPixel(px, py, 1);
    }
  }
}
