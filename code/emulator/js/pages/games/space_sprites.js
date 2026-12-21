// What Glider and Box Blaster draw alike (ui/pages/games/space_sprites).
const spaceSprites = (() => {
  const MID_Y = BODY_Y + BODY_H / 2 /* the middle of the field, on the screen */, HEART = [0xD8, 0xF8, 0xF8, 0x70, 0x20];
  const ROW1_Y = 2, ROW2_Y = 9;                       // the header's two rows of tiny text
  const COMBO_X = SCREEN_W - 7, BAR_W = 12, COMBO_END = COMBO_X - BAR_W;   // the combo takes the space from COMBO_END on

  // (x, y) in the world is at (screenX, MID_Y) on the screen.
  let cam = { x: 0, y: 0, screenX: 0 };
  const setCamera = (x, y, screenX) => { cam = { x, y, screenX }; };
  const px = units => roundf(units / space.UNITS);
  const sx = x => cam.screenX + px(x - cam.x), sy = y => MID_Y + px(y - cam.y);
  const offScreen = (x, r) => x + r < 0 || x - r >= SCREEN_W;

  // 5 x 5, one byte per row, centred on (x, y)
  const picture = (bits, x, y, color = 1) => display.drawBitmap(x - 2, y - 2, bits, 5, 5, color);

  // A dart with its nose at `angle`: the player's is filled, an enemy's an outline.
  function drawDart(x, y, angle, filled) {
    const c = Math.cos(angle), s = Math.sin(angle);
    const at = (along, side) => [x + roundf(along * c - side * s), y + roundf(along * s + side * c)];
    const nose = at(4, 0), tail = at(-1, 0);
    for (const wing of [at(-3, -3), at(-3, 3)]) {
      if (filled) display.fillTriangle(...nose, ...tail, ...wing, 1);
      display.drawLine(...nose, ...wing, 1);
      display.drawLine(...wing, ...tail, 1);
    }
  }

  function drawRock(r) {
    const CORNERS = 7, x = sx(r.x), y = sy(r.y), size = px(r.r);
    if (offScreen(x, size + 1)) return;
    display.fillCircle(x, y, size - 1, 0);
    const corners = Array.from({ length: CORNERS }, (_, i) => {
      const a = r.angle + i * 2 * Math.PI / CORNERS, len = r.r * ((r.shape >> i) & 1 ? 1.1 : 0.85);
      return [x + px(Math.cos(a) * len), y + px(Math.sin(a) * len)];
    });
    corners.forEach((c, i) => display.drawLine(...c, ...corners[(i + 1) % CORNERS], 1));
  }

  function drawShot(s, camVx, camVy) {                // the player's: a streak as long as it flies in this time
    const BACK = 0.02;
    display.drawLine(sx(s.x - (s.vx - camVx) * BACK), sy(s.y - (s.vy - camVy) * BACK), sx(s.x), sy(s.y), 1);
  }
  const drawBullet = b => display.fillRect(sx(b.x) - 1, sy(b.y) - 1, 3, 3, 1);   // an enemy's

  function drawDebris(debris) {
    const d = display;
    for (const c of debris.chips) d.drawPixel(sx(c.x), sy(c.y), 1);
    for (const r of debris.rings) d.drawCircle(sx(r.x), sy(r.y), px(r.size * (0.5 + r.age / SpaceDebris.RING_S)), 1);
    for (const l of debris.labels) {
      const points = String(l.points), w = gameTinyWidth(points), x = sx(l.x) - idiv(w, 2), y = sy(l.y) - idiv(GAME_TINY_H, 2);
      d.fillRect(x - 1, y - 1, w + 2, GAME_TINY_H + 2, 0);
      gameTinyDraw(points, x, y);
    }
  }

  // The score at the right of the header, and below it the combo (multiplier 0 = none) and its time left, 1..0
  function drawScoreAndCombo(points, multiplier, comboLeft) {
    const score = String(points);
    gameTinyDraw(score, SCREEN_W - gameTinyWidth(score), ROW1_Y);
    if (!multiplier) return;
    gameTinyDraw("x" + multiplier, COMBO_X, ROW2_Y);
    const w = roundf(BAR_W * comboLeft);
    display.fillRect(COMBO_X - 2 - w, ROW2_Y + 2, w, 2, 1);
  }

  return { MID_Y, HEART, ROW1_Y, ROW2_Y, COMBO_END, setCamera, px, sx, sy, offScreen, picture,
    drawDart, drawRock, drawShot, drawBullet, drawDebris, drawScoreAndCombo };
})();
