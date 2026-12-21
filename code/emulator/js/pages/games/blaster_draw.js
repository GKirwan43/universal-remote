// How a round of Box Blaster looks (ui/pages/games/blaster_draw). The field fills the page body.
const { blasterDrawField, blasterDrawHud } = (() => {
  const { HEART, setCamera, px, sx, sy, picture, drawDart, drawRock, drawShot, drawBullet, drawDebris, drawScoreAndCombo } = spaceSprites;

  // A cube seen from the side it is turned to: the three faces in view.
  function drawBox(b) {
    const SIDE = 0.8;                                 // of its size, so that its corners don't stick out too far
    const half = b.size * BlasterGame.boxScale(b) * SIDE / space.UNITS;
    if (half < 0.5) return;
    const ct = Math.cos(b.turn), st = Math.sin(b.turn), ci = Math.cos(b.tilt), si = Math.sin(b.tilt);
    // Where its three axes point, on the screen and towards the viewer.
    const axis = [[ct, st * si, st * ci], [0, ci, -si], [-st, ct * si, ct * ci]].map(a => a[2] < 0 ? a.map(v => -v) : a);
    const midX = sx(b.x), midY = sy(b.y), fill = b.kick > 0.5 ? 1 : 0;   // lights up when hit
    for (let f = 0; f < 3; f++) {
      const n = axis[f], u = axis[(f + 1) % 3], v = axis[(f + 2) % 3];
      const c = [[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([su, sv]) =>
        [roundf(midX + half * (n[0] + su * u[0] + sv * v[0])), roundf(midY + half * (n[1] + su * u[1] + sv * v[1]))]);
      display.fillTriangle(...c[0], ...c[1], ...c[2], fill);
      display.fillTriangle(...c[0], ...c[2], ...c[3], fill);
      c.forEach((p, i) => display.drawLine(...p, ...c[(i + 1) % 4], 1));
    }
  }

  function drawTarget({ target }) {                   // four corners around what the gun is aimed at
    const ARM = 2;
    if (!target) return;
    const x = sx(target.x), y = sy(target.y), r = px(target.r) + 3;
    for (const i of [-1, 1])
      for (const j of [-1, 1]) {
        display.drawLine(x + i * r, y + j * r, x + i * (r - ARM), y + j * r, 1);
        display.drawLine(x + i * r, y + j * r, x + i * r, y + j * (r - ARM), 1);
      }
  }

  function blasterDrawField(g) {
    setCamera(0, BlasterGame.H / 2, 0);               // it stands still: the whole field is in view
    g.boxes.forEach(drawBox);
    g.rocks.forEach(drawRock);
    for (const e of g.enemies) drawDart(sx(e.x), sy(e.y), e.angle, false);
    for (const s of g.shots) drawShot(s, 0, 0);
    g.bullets.forEach(drawBullet);
    if (g.lives && !(g.safe > 0 && (Math.floor(g.time * 14) & 1))) drawDart(sx(g.x), sy(g.y), g.angle, true);   // blinks while nothing can hurt it
    drawTarget(g);
    drawDebris(g.debris);
    if (g.sinceFlash < BlasterGame.FLASH_S) display.fillRect(0, BODY_Y, SCREEN_W, BODY_H, 2);   // 2 = invert
  }

  // The readouts, in the place of the page header: pause icon, lives | seconds left | score, combo
  function blasterDrawHud(g) {
    gameHeaderClear();
    for (let i = 0; i < g.lives; i++) picture(HEART, HEADER_TEXT_X + 3 + i * 7, HEADER_H / 2 - 1);
    printCentred(String(Math.ceil(g.timeLeft)), TEXT_Y);
    drawScoreAndCombo(g.score, g.combo ? g.multiplier() : 0, g.comboLeft / BlasterGame.COMBO_S);
  }

  return { blasterDrawField, blasterDrawHud };
})();
