// The icon library (ui/icons).
const W = 1, K = 0, X = 2;
const mk = (w, h, draw) => ({ w, h, draw, bitmap: null });
const mkBits = (w, h, bitmap) => ({ w, h, draw: null, bitmap });

const ICON_HOME_ASSISTANT = mk(32, 32, (g, x, y) => {
  g.fillTriangle(x + 16, y + 1, x + 2, y + 15, x + 30, y + 15, W);
  g.fillTriangle(x + 15, y + 1, x + 2, y + 15, x + 29, y + 15, W);
  g.fillRect(x + 2, y + 15, 29, 17, W);
  g.fillRect(x + 15, y + 9, 2, 23, K);
  g.fillCircle(x + 16, y + 8, 2, K);
  g.fillCircle(x + 9, y + 17, 2, K);
  g.fillCircle(x + 23, y + 13, 2, K);
  for (let d = 0; d < 2; d++) {
    g.drawLine(x + 9 + d, y + 17, x + 15 + d, y + 23, K);
    g.drawLine(x + 23 - d, y + 13, x + 16 - d, y + 20, K);
  }
});
const ICON_SETTINGS = mk(32, 32, (g, x, y) => {
  for (let i = 0; i < 8; i++) {
    const a = i * Math.fround(Math.PI) / 4;
    g.fillCircle(x + 16 + roundf(Math.cos(a) * 12), y + 16 + roundf(Math.sin(a) * 12), 2, W);
  }
  g.fillCircle(x + 16, y + 16, 10, W);
  g.fillCircle(x + 16, y + 16, 4, K);
});
// Spotify logo: a disc with three arcs cut out, widest on top. Each arc is drawn a column at a
// time: [top y at the middle, curve radius, thickness, half-width]; end columns are 1 px thinner.
const ICON_SPOTIFY = mk(32, 32, (g, x, y) => {
  g.fillCircle(x + 16, y + 16, 15, W);
  const BARS = [[9, 22, 3, 10], [15, 20, 3, 8], [21, 18, 2, 6]];
  for (const [top, r, t, hw] of BARS)
    for (let dx = -hw; dx <= hw; dx++) {
      const end = Math.abs(dx) === hw ? 1 : 0;
      g.drawFastVLine(x + 16 + dx, y + top + roundf(dx * dx / (2 * r)) + end, t - end, K);
    }
});

const ICON_GAMES = mk(32, 32, (g, x, y) => {      // gamepad: body, two grips, d-pad and buttons cut out
  g.fillRoundRect(x + 1, y + 7, 30, 15, 7, W);
  g.fillCircle(x + 6, y + 21, 5, W);
  g.fillCircle(x + 25, y + 21, 5, W);
  g.fillRect(x + 5, y + 13, 8, 2, K);
  g.fillRect(x + 8, y + 10, 2, 8, K);
  g.fillRect(x + 20, y + 15, 3, 3, K);
  g.fillRect(x + 24, y + 11, 3, 3, K);
});

// ---- playback
const ICON_PLAY = mk(12, 11, (g, x, y) => g.fillTriangle(x + 2, y, x + 2, y + 10, x + 10, y + 5, W));
const ICON_PAUSE = mk(12, 11, (g, x, y) => { g.fillRect(x + 2, y, 3, 11, W); g.fillRect(x + 7, y, 3, 11, W); });
// "<" or ">", 2 px thick, arm + 2 px wide and 2 * arm + 1 tall.
const mkChevron = (arm, right) => mk(arm + 2, 2 * arm + 1, (g, x, y) => {
  const tip = x + (right ? arm : 0), open = x + (right ? 0 : arm);
  for (let k = 0; k < 2; k++) {
    g.drawLine(open + k, y, tip + k, y + arm, W);
    g.drawLine(tip + k, y + arm, open + k, y + 2 * arm, W);
  }
});
const ICON_PREV = mkChevron(4, false), ICON_NEXT = mkChevron(4, true);
const ICON_CHEVRON_LEFT = mkChevron(5, false), ICON_CHEVRON_RIGHT = mkChevron(5, true);

const ICON_SM_WIFI = mkBits(8, 8, [0x00, 0x3C, 0x42, 0x99, 0x24, 0x08, 0x00, 0x00]);
const ICON_SM_INFO = mkBits(8, 8, [0x30, 0x30, 0x00, 0x30, 0x30, 0x30, 0x30, 0x30]);
const ICON_SM_UPDATE = mkBits(8, 8, [0x18, 0x18, 0x7E, 0x3C, 0x18, 0x00, 0x81, 0xFF]);
const ICON_SM_POWER = mkBits(8, 8, [0x18, 0x5A, 0x99, 0x99, 0x81, 0x81, 0x42, 0x3C]);
const ICON_SM_SNAKE = mkBits(8, 8, [0x00, 0x07, 0x77, 0x54, 0x54, 0x54, 0xDC, 0x00]);
const ICON_SM_BIRD = mkBits(8, 8, [0x00, 0x3C, 0x7A, 0xFE, 0x8F, 0x7C, 0x38, 0x00]);
const ICON_SM_SHIP = mkBits(8, 8, [0x00, 0xC0, 0x70, 0x3C, 0x3F, 0x3C, 0x70, 0xC0]);
const ICON_SM_BOX = mkBits(8, 8, [0x3F, 0x43, 0xFD, 0x85, 0x85, 0x85, 0x86, 0xFC]);
const ICON_BACK = mkBits(5, 7, [0x18, 0x30, 0x60, 0xC0, 0x60, 0x30, 0x18]);
const ICON_BACK_PAUSE = mkBits(5, 7, [0xD8, 0xD8, 0xD8, 0xD8, 0xD8, 0xD8, 0xD8]);

const drawWifi = (g, x, y, bars) => {
  for (let i = 0; i < 4; i++) {
    const h = 2 + i * 2, bx = x + i * 3;
    if (i < bars) g.fillRect(bx, y + 8 - h, 2, h, W);
    else g.drawPixel(bx, y + 7, W);
  }
  if (bars <= 0) g.drawLine(x, y + 7, x + 10, y, W);
};
const drawBatteryBody = (g, x, y, pct) => {
  g.drawRect(x, y, 13, 7, W);
  g.fillRect(x + 13, y + 2, 2, 3, W);
  const w = idiv(constrain(pct, 0, 100) * 9, 100);
  if (w > 0) g.fillRect(x + 2, y + 2, w, 3, W);
};
const ICON_WIFI = mk(11, 8, drawWifi);
const ICON_BATTERY = mk(15, 7, drawBatteryBody);
const ICON_BATTERY_CHARGING = mk(15, 7, (g, x, y, pct) => {
  drawBatteryBody(g, x, y, pct);
  g.drawFastVLine(x + 6, y + 1, 5, X);
});

function drawIcon(g, icon, x, y, value = 0) {
  if (icon.draw) icon.draw(g, x, y, value);
  else if (icon.bitmap) g.drawBitmap(x, y, icon.bitmap, icon.w, icon.h, 1);
}
