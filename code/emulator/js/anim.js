// Tweens and animations (ui/anim).
const easeOut = t => { const u = 256 - t; return 256 - ((u * u * u) >> 16); };
const easeInOut = t => {
  if (t < 128) return (4 * t * t * t) >> 16;
  const u = 256 - t; return 256 - ((4 * u * u * u) >> 16);
};
const easeOutBack = t => {
  const C1 = 435, C3 = 691, x = t - 256, x2 = (x * x) >> 8, x3 = (x2 * x) >> 8;
  return 256 + ((C3 * x3) >> 8) + ((C1 * x2) >> 8);
};
const easeBump = t => {
  if (t < 64) { const u = 256 - t * 4; return 256 - ((u * u) >> 8); }
  const v = idiv((t - 64) * 256, 192);
  return 256 - easeInOut(v);
};

class Tween {
  constructor() { this.from = 0; this.to = 0; this.dur = 0; this.start = 0; this.ease = easeOut; }
  set(v) { this.from = this.to = v; this.dur = 0; }
  run(f, t, ms, e = easeOut) { this.from = f; this.to = t; this.dur = ms; this.start = millis(); this.ease = e; }
  active() { return this.dur > 0 && millis() - this.start < this.dur; }
  value() {
    if (!this.dur) return this.to;
    const t = this.active() ? idiv((millis() - this.start) * 256, this.dur) : 256;
    return this.from + (((this.to - this.from) * this.ease(t)) >> 8);
  }
}

const ANIM_LEFT = 0, ANIM_RIGHT = 1, ANIM_UP = 2, ANIM_DOWN = 3;
const ANIM_ONE = 256;

class Anim {
  constructor() { this.x = new Tween(); this.y = new Tween(); this.s = new Tween(); this.s.set(ANIM_ONE); }
  dx() { return this.x.value(); }
  dy() { return this.y.value(); }
  scale() { return this.s.value(); }
  active() { return this.x.active() || this.y.active() || this.s.active(); }
  slideIn(moving, dist = 64, ms = 180) {
    const horizontal = moving === ANIM_LEFT || moving === ANIM_RIGHT;
    const dir = (moving === ANIM_LEFT || moving === ANIM_UP) ? -1 : 1;
    const axis = horizontal ? this.x : this.y, other = horizontal ? this.y : this.x;
    this.s.set(ANIM_ONE); other.set(0);
    axis.run(-dir * dist, 0, ms, easeOut);
  }
  pop(ms = 240) { this.x.set(0); this.y.set(0); this.s.run(0, ANIM_ONE, ms, easeOutBack); }
  bump(peak = 358, ms = 200) { this.x.set(0); this.y.set(0); this.s.run(ANIM_ONE, peak, ms, easeBump); }
}

let frameActive = false, wakeSet = false, wakeAt = 0;
const animFrameBegin = () => { frameActive = false; wakeSet = false; };
const animFrameActive = () => frameActive;
const animRequestFrame = () => { frameActive = true; };
function animRequestFrameIn(ms) {               // one redraw later, without running at 30 fps
  const at = millis() + ms;
  if (!wakeSet || at < wakeAt) wakeAt = at;     // keep the earliest
  wakeSet = true;
}
const animWakeDue = () => wakeSet && millis() >= wakeAt;

const scratchIcon = new Gfx(32, 32), scratchText = new Gfx(32 * 6, 8);

// Nearest-neighbour blit of a scratch canvas with the Anim transform, clipped to the body.
function blit(g, src, sw, sh, x, y, a) {
  const s = a.scale();
  // Growing (s > 1): add the same number of pixels to width and height, so a tall icon like the
  // 7 x 11 chevron doesn't swell more vertically. Shrinking keeps the plain ratio.
  const grow = s > ANIM_ONE ? (Math.min(sw, sh) * (s - ANIM_ONE)) >> 8 : 0;
  const dw = grow ? sw + grow : (sw * s) >> 8, dh = grow ? sh + grow : (sh * s) >> 8;
  if (dw <= 0 || dh <= 0) return;
  const ox = x + a.dx() + idiv(sw - dw, 2);
  const oy = y + a.dy() + idiv(sh - dh, 2);
  for (let j = 0; j < dh; j++) {
    const py = oy + j;
    if (py < BODY_Y || py >= SCREEN_H) continue;
    const row = idiv(j * sh, dh);
    for (let i = 0; i < dw; i++) {
      const px = ox + i;
      if (px < 0 || px >= SCREEN_W) continue;
      if (src.buf[row * src.w + idiv(i * sw, dw)]) g.drawPixel(px, py, 1);
    }
  }
}

function drawIconAnim(g, icon, x, y, a, value = 0) {
  if (a.active()) frameActive = true;
  if (icon.w > 32 || icon.h > 32) { drawIcon(g, icon, x + a.dx(), y + a.dy(), value); return; }
  scratchIcon.fillScreen(0);
  drawIcon(scratchIcon, icon, 0, 0, value);
  blit(g, scratchIcon, icon.w, icon.h, x, y, a);
}

function drawTextAnim(g, text, x, y, a) {
  if (a.active()) frameActive = true;
  const w = Math.min(text.length, 32) * 6;
  if (w === 0) return;
  scratchText.fillScreen(0);
  scratchText.setTextColor(1);
  scratchText.setCursor(0, 0);
  scratchText.print(text);
  blit(g, scratchText, w, 8, x, y, a);
}
