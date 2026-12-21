// How a game of Glider looks (ui/pages/games/glider_draw). The field fills the page body.
const { gliderDrawField, gliderDrawHud } = (() => {
  const G = GliderGame;
  const { MID_Y, HEART, ROW1_Y, ROW2_Y, COMBO_END, setCamera, px, sx, sy, offScreen, picture,
    drawDart, drawRock, drawShot, drawBullet, drawDebris, drawScoreAndCombo } = spaceSprites;

  // 5 x 5 pictures, one byte per row, centred on (x, y).
  const COIN = [0x70, 0x88, 0x88, 0x88, 0x70], COIN_EDGE = [0x20, 0x50, 0x50, 0x50, 0x20];   // edge: turned half away
  const POWER_UPS = {
    shield: [0xF8, 0x88, 0x88, 0x50, 0x20], rapid: [0x30, 0x60, 0xF8, 0x30, 0x60],
    repel: [0xA8, 0x00, 0xA8, 0x00, 0xA8], life: HEART,
  };

  // ---- world
  // Two walls, with a sparse pattern outside them that moves with the world.
  function drawWalls(g) {
    const EVERY = 4, d = display, worldX = px(g.x), worldY = px(g.y);
    const at = x => { const w = g.track.walls(g.x + (x - G.SHIP_PX) * space.UNITS); return { t: sy(w.top), b: sy(w.bottom) }; };
    let from = at(0);
    for (let x0 = 0; x0 < SCREEN_W; x0 += EVERY) {
      const to = at(x0 + EVERY);
      d.drawLine(x0, from.t, x0 + EVERY, to.t, 1);
      d.drawLine(x0, from.t - 1, x0 + EVERY, to.t - 1, 1);
      d.drawLine(x0, from.b, x0 + EVERY, to.b, 1);
      d.drawLine(x0, from.b + 1, x0 + EVERY, to.b + 1, 1);
      // One dot in every 4 x 4 pixels, every other column of them half a step lower.
      const x = x0 + (-(worldX + x0) & (EVERY - 1)), shift = ((worldX + x) & 4) / 2;
      for (let y = BODY_Y + (-(worldY + BODY_Y + shift) & 3); y < SCREEN_H; y += 4)
        if (y < Math.min(from.t, to.t) - 2 || y > Math.max(from.b, to.b) + 2) d.drawPixel(x, y, 1);
      from = to;
    }
  }

  function drawPad(g) {
    const CHEVRONS = 3, APART = 6, ARM = 4, d = display;
    if (!g.pad || offScreen(sx(g.pad.x), G.BOOST_HALF_LENGTH / space.UNITS + ARM)) return;
    const lit = Math.floor(g.time * 8) % (CHEVRONS + 1);   // they light up one after the other
    for (let i = 0; i < CHEVRONS; i++) {
      const at = g.pad.x + (i - 1) * APART * space.UNITS, x = sx(at), y = sy(g.padY(at));
      for (let k = 0; k <= (i === lit ? 1 : 0); k++) {
        d.drawLine(x + k - ARM / 2, y - ARM, x + k + ARM / 2, y, 1);
        d.drawLine(x + k + ARM / 2, y, x + k - ARM / 2, y + ARM, 1);
      }
    }
  }

  function drawIce({ ice }) {                         // a dotted edge, with frost inside
    if (!ice) return;
    const x = sx(ice.x), y = sy(ice.y), r = px(ice.r);
    if (offScreen(x, r)) return;
    for (let j = -r; j <= r; j++)
      for (let i = -r; i <= r; i++) {
        const d2 = i * i + j * j, inner = (r - 1) * (r - 1), edge = d2 > inner && d2 <= r * r;
        if ((edge && ((i + j) & 1)) || (d2 < inner && (i + 2 * j) % 5 === 0)) display.drawPixel(x + i, y + j, 1);
      }
  }

  function drawPickups(g) {
    const edgeOn = (Math.floor(g.time * 4) & 3) === 3;     // the coins turn
    for (const c of g.coinLine) picture(edgeOn ? COIN_EDGE : COIN, sx(c.x), sy(c.y));
    if (!g.powerUp) return;
    const x = sx(g.powerUp.x), y = sy(g.powerUp.y) + (Math.floor(g.time * 3) & 1);   // it bobs
    if (offScreen(x, 5)) return;
    display.fillRoundRect(x - 4, y - 4, 9, 9, 2, 1);
    picture(POWER_UPS[g.powerUp.kind], x, y, 0);
  }

  function drawBodies(g) {
    const d = display;
    for (const b of g.bodies) {
      const x = sx(b.x), y = sy(b.y), r = px(b.r);
      if ((b.planet && !b.planet.hitsLeft) || offScreen(x, r + 4)) continue;
      if (!b.planet) {                                // a sun: a disc with rays that flicker
        d.fillCircle(x, y, r, 1);
        const a = r + 2, o = r + 3 + (Math.floor(g.time * 4) & 1), dIn = idiv(a * 7, 10), dOut = idiv(o * 7, 10);
        for (const s of [-1, 1]) {
          d.drawLine(x + s * a, y, x + s * o, y, 1);
          d.drawLine(x, y + s * a, x, y + s * o, 1);
          d.drawLine(x + s * dIn, y + s * dIn, x + s * dOut, y + s * dOut, 1);
          d.drawLine(x + s * dIn, y - s * dIn, x + s * dOut, y - s * dOut, 1);
        }
        continue;
      }
      d.fillCircle(x, y, r, b.planet.flash > 0 ? 1 : 0);
      d.drawCircle(x, y, r, 1);
      d.drawLine(x - r - 2, y + 1, x + r + 2, y - 1, 1);   // its ring
    }
  }

  // ---- ships
  function drawShip(g) {
    const d = display, x = G.SHIP_PX, y = MID_Y, blink = Math.floor(g.time * 14) & 1;
    if (g.on("saved") && blink) return;               // can't be hurt
    drawDart(x, y, g.angle, true);
    const flame = (g.on("boost") ? 9 : 2) + 2 * blink, c = Math.cos(g.angle), s = Math.sin(g.angle);
    d.drawLine(x - roundf(3 * c), y - roundf(3 * s), x - roundf((3 + flame) * c), y - roundf((3 + flame) * s), 1);
    // These blink when they are about to run out.
    if (g.on("shield") && (g.fraction("shield") > 0.2 || blink)) d.drawCircle(x, y, 7, 1);
    if (g.on("repel") && (g.fraction("repel") > 0.2 || blink))
      for (let i = 0; i < 16; i++) {
        const a = i * 2 * Math.PI / 16 + g.time, r = G.REPEL_R / space.UNITS;
        d.drawPixel(x + roundf(Math.cos(a) * r), y + roundf(Math.sin(a) * r), 1);
      }
  }

  function drawRaider(g) {
    const r = g.raider;
    if (!r) return;
    const y = MID_Y + px(r.oy);
    if (r.seen) drawDart(G.SHIP_PX + px(r.ox), y, r.heading, false);
    else if (Math.floor(g.time * 6) & 1)              // on its way: a warning at the edge it will come from
      printText("!", SCREEN_W - FONT_W, constrain(y - FONT_H / 2, BODY_Y, SCREEN_H - FONT_H));
  }

  function drawBullets(g) {
    for (const s of g.shots) drawShot(s, g.vx, g.vy);
    g.bullets.forEach(drawBullet);
  }

  function gliderDrawField(g, shipAlive) {
    setCamera(g.x, g.y, G.SHIP_PX);
    drawWalls(g);
    drawPad(g);
    drawIce(g);
    drawBodies(g);
    drawPickups(g);
    g.rocks.forEach(drawRock);
    drawRaider(g);
    drawBullets(g);
    if (shipAlive) drawShip(g);
    drawDebris(g.debris);
  }

  // The readouts, in the place of the page header, as there's no room for them over the field:
  //   pause icon | ammo: longer with each upgrade    | the latest effect    | score
  //              | coins towards the next upgrade    | and its time left    | extra life, combo and its time left
  function drawAmmo(g) {
    const X0 = HEADER_TEXT_X, AMMO_W = 20, TIER_W = 2, H = 4, d = display;
    const w = AMMO_W + TIER_W * g.ammoTier;
    const level = g.on("rapid") ? 1 : g.ammo / g.ammoCap();   // rapid fire doesn't use any
    d.drawRect(X0, ROW1_Y, w, H, 1);
    if (g.on("freeze")) d.drawLine(X0, ROW1_Y + H - 1, X0 + w - 1, ROW1_Y, 1);   // crossed out
    else d.fillRect(X0 + 1, ROW1_Y + 1, roundf((w - 2) * level), H - 2, 1);
  }
  function drawCoinCount(g) {
    picture(COIN, HEADER_TEXT_X + 2, ROW2_Y + 2);
    gameTinyDraw(g.coinsNeeded() ? `${g.coins}/${g.coinsNeeded()}` : "MAX", HEADER_TEXT_X + 7, ROW2_Y);
  }
  function drawEffect(g) {
    const e = g.latestEffect();
    if (!e) return;
    const { name } = GLIDER_EFFECTS[e], w = gameTinyWidth(name), x = idiv(SCREEN_W - w, 2);
    gameTinyDraw(name, x, 4);
    display.drawFastHLine(x, 11, roundf(w * g.fraction(e)), 1);
  }
  function drawScore(g) {
    drawScoreAndCombo(g.score(), g.combo ? g.multiplier() : 0, g.comboLeft / G.COMBO_S);
    if (g.extraLife) picture(HEART, COMBO_END - 7, ROW2_Y + 2);
  }

  function gliderDrawHud(g) {
    gameHeaderClear();
    drawAmmo(g);
    drawCoinCount(g);
    drawEffect(g);
    drawScore(g);
  }

  return { gliderDrawField, gliderDrawHud };
})();
