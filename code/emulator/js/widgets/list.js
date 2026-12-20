// ---- list
const ROW_H = 12, ROWS = idiv(BODY_H, ROW_H), LIST_W = SCREEN_W - 3;
const LIST_ICON_X = 3, LIST_TEXT_X = 6, LIST_TEXT_X_IC = 16, LIST_TEXT_DY = idiv(ROW_H - FONT_H, 2);
const ARROW_H = 7, ARROW_X = LIST_W - 7, MOVE_MS = 150;
const listCanvas = new Gfx(SCREEN_W, BODY_H);

const makeList = (items, count, wrap = false) =>
  ({ items, count, wrap, sel: 0, top: 0, barY: new Tween(), scrollY: new Tween() });

function listReset(l) { l.sel = 0; l.top = 0; l.barY.set(0); l.scrollY.set(0); }

function listMoveTo(l) {
  if (l.sel < l.top) l.top = l.sel;
  else if (l.sel >= l.top + ROWS) l.top = l.sel - ROWS + 1;
  l.barY.run(l.barY.value(), l.sel * ROW_H, MOVE_MS, easeOut);
  l.scrollY.run(l.scrollY.value(), l.top * ROW_H, MOVE_MS, easeOut);
}

function drawListArrow(g, x, y) {
  g.drawLine(x, y, x + 3, y + 3, 1);
  g.drawLine(x + 3, y + 3, x, y + ARROW_H - 1, 1);
}

function listDraw(l) {
  if (l.count <= 0) return;
  if (l.barY.active() || l.scrollY.active()) animRequestFrame();
  const scroll = l.scrollY.value();
  const barTop = l.barY.value() - scroll;

  const c = listCanvas;
  c.fillScreen(0);
  c.setTextColor(1);
  const hasIcons = !!l.items[0].icon;

  const first = idiv(scroll, ROW_H);
  for (let i = first; i < l.count && i <= first + ROWS; i++) {
    const it = l.items[i];
    const y = i * ROW_H - scroll;
    if (hasIcons && it.icon) drawIcon(c, it.icon, LIST_ICON_X, y + idiv(ROW_H - it.icon.h, 2));
    c.setCursor(hasIcons ? LIST_TEXT_X_IC : LIST_TEXT_X, y + LIST_TEXT_DY);
    c.print(it.label);
    if (it.target) drawListArrow(c, ARROW_X, y + idiv(ROW_H - ARROW_H, 2));
  }

  for (let yy = Math.max(0, barTop); yy < Math.min(BODY_H, barTop + ROW_H); yy++)
    for (let xx = 0; xx < LIST_W; xx++)
      c.drawPixel(xx, yy, c.getPixel(xx, yy) ? 0 : 1);
  c.drawPixel(0, barTop, 0);
  c.drawPixel(LIST_W - 1, barTop, 0);
  c.drawPixel(0, barTop + ROW_H - 1, 0);
  c.drawPixel(LIST_W - 1, barTop + ROW_H - 1, 0);

  if (l.count > ROWS) {
    const thumbH = Math.max(4, idiv(BODY_H * ROWS, l.count));
    const thumbY = idiv((BODY_H - thumbH) * scroll, (l.count - ROWS) * ROW_H);
    c.drawFastVLine(SCREEN_W - 1, thumbY, thumbH, 1);
  }
  display.blitLit(c, 0, BODY_Y);
}

function listHandle(l, b) {
  if (l.count <= 0) return false;
  switch (b) {
    case BTN.UP:
      if (l.sel > 0) l.sel--; else if (l.wrap) l.sel = l.count - 1;
      listMoveTo(l); return true;
    case BTN.DOWN:
      if (l.sel < l.count - 1) l.sel++; else if (l.wrap) l.sel = 0;
      listMoveTo(l); return true;
    case BTN.CENTRE: {
      const it = l.items[l.sel];
      widgetActivate(it.label, it.target, it.onSelect);
      return true;
    }
    default: return false;
  }
}
