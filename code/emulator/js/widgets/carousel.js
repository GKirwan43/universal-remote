// ---- carousel
const CAR_ICON_SIZE = 32, CAR_ICON_X = idiv(SCREEN_W - CAR_ICON_SIZE, 2), CAR_ICON_Y = BODY_Y + 1;
const CAR_LABEL_Y = CAR_ICON_Y + CAR_ICON_SIZE + 4;
const SLIDE_PX = 18, SLIDE_MS = 160, ARROW_GAP = 15, ARROW_POP = 307;

const makeCarousel = (items, count, wrap = false) =>
  ({ items, count, wrap, sel: 0, itemAnim: new Anim(), leftArrow: new Anim(), rightArrow: new Anim() });

const carouselEnter = c => c.itemAnim.pop();

function carouselDraw(c) {
  if (c.count <= 0) return;
  const d = display, it = c.items[c.sel];
  drawIconAnim(d, it.icon, CAR_ICON_X, CAR_ICON_Y, c.itemAnim);
  drawTextAnim(d, it.label, idiv(SCREEN_W - it.label.length * FONT_W, 2), CAR_LABEL_Y, c.itemAnim);
  const canLeft = c.wrap || c.sel > 0, canRight = c.wrap || c.sel < c.count - 1;
  const arrowY = CAR_ICON_Y + idiv(CAR_ICON_SIZE - ICON_CHEVRON_LEFT.h, 2);
  if (canLeft) drawIconAnim(d, ICON_CHEVRON_LEFT, CAR_ICON_X - ARROW_GAP - ICON_CHEVRON_LEFT.w, arrowY, c.leftArrow);
  if (canRight) drawIconAnim(d, ICON_CHEVRON_RIGHT, CAR_ICON_X + CAR_ICON_SIZE + ARROW_GAP, arrowY, c.rightArrow);
}

function carouselStep(c, dir) {
  let next = c.sel + dir;
  if (next < 0 || next >= c.count) {
    if (!c.wrap) return;
    next = (next + c.count) % c.count;
  }
  c.sel = next;
  c.itemAnim.slideIn(dir > 0 ? ANIM_LEFT : ANIM_RIGHT, SLIDE_PX, SLIDE_MS);
  (dir > 0 ? c.rightArrow : c.leftArrow).bump(ARROW_POP);
}

function carouselHandle(c, b) {
  if (c.count <= 0) return false;
  switch (b) {
    case BTN.LEFT: carouselStep(c, -1); return true;
    case BTN.RIGHT: carouselStep(c, +1); return true;
    case BTN.CENTRE: {
      const it = c.items[c.sel];
      widgetActivate(it.label, it.target, it.onSelect);
      return true;
    }
    default: return false;
  }
}
