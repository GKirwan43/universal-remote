// Games > Snake (ui/pages/games/snake_page)
const snakePage = (() => {
  const CELL = 6, INK = CELL - 1;
  const FIELD_W = SnakeGame.COLS * CELL - 1, FIELD_H = SnakeGame.ROWS * CELL - 1;   // the cells, without the wall
  const FIELD_X = idiv(SCREEN_W - FIELD_W, 2), FIELD_Y = BODY_Y + idiv(BODY_H - FIELD_H, 2);
  const SLOW_MS = 210, FAST_MS = 110, SPEEDUP_MS = 3;

  const game = new SnakeGame();
  let state = "Ready", best = 0, lastStep = 0, pausedAt = 0;

  function saveBest() {
    if (game.score <= best) return;
    best = game.score;
    storeSetSnakeBest(best);
  }

  function step() {
    const before = game.score, alive = game.step();
    if (game.score > before) soundTone(1320, 30);
    if (alive) return;
    state = "Over";
    saveBest();
    soundTone(220, 250);
  }

  const stepMs = () => Math.max(FAST_MS, SLOW_MS - game.score * SPEEDUP_MS);

  // The snake moves a cell per step but is drawn gliding there a pixel at a time: how far into the
  // current step it is, 0..CELL px.
  const slidePx = () => Math.min(CELL, idiv((millis() - lastStep) * CELL, stepMs()));

  function run() {
    if (state !== "Playing") return;
    const now = millis(), ms = stepMs();
    if (now - lastStep >= ms) {
      lastStep += ms;                                 // not `now`: a late frame would make the snake stutter
      if (now - lastStep >= ms) lastStep = now;       // held up for long: don't rush to catch up
      step();
    }
    animRequestFrameIn(Math.max(0, Math.ceil((slidePx() + 1) * stepMs() / CELL) - (millis() - lastStep)));
  }

  // ---- drawing
  // 3 x 5 glyphs for the score, smaller than the normal font. One octal digit per row, top row first.
  const TINY_SCORE = [0o34216, 0o03443, 0o02552, 0o03444, 0o03563, 0o02020];   // "Score:"
  const TINY_DIGIT = [0o75557, 0o26227, 0o71747, 0o71717, 0o55711, 0o74717, 0o74757, 0o71111, 0o75757, 0o75717];
  const TINY_W = 4, TINY_H = 5;                       // width includes 1 px of trailing space

  function drawTiny(glyph, x, y) {
    for (let i = 0; i < 15; i++)
      if (glyph & (1 << (14 - i))) display.drawPixel(x + i % 3, y + idiv(i, 3), 1);
  }
  // Is cell `c` under (or touching) a score `w` px wide at `x`, along the top of the field?
  function underScore(c, x, w) {
    const cx = FIELD_X + c.x * CELL;
    return c.y * CELL <= TINY_H && cx + INK >= x && cx <= x + w;
  }
  // Top centre; top right, then top left, while the snake or the food is there; hidden if all are taken.
  function drawScore() {
    const digits = String(game.score), label = TINY_SCORE.length + 1;   // and a space
    const w = (label + digits.length) * TINY_W - 1;
    const x = [idiv(SCREEN_W - w, 2), FIELD_X + FIELD_W - w, FIELD_X]
      .find(x => ![game.food, ...game.body].some(c => underScore(c, x, w)));
    if (x === undefined) return;
    TINY_SCORE.forEach((g, i) => drawTiny(g, x + i * TINY_W, FIELD_Y));
    [...digits].forEach((c, i) => drawTiny(TINY_DIGIT[+c], x + (label + i) * TINY_W, FIELD_Y));
  }

  // `px` of the way from a cell to the one next to it.
  const slide = (from, to, px) =>
    ({ x: FIELD_X + from.x * CELL + (to.x - from.x) * px, y: FIELD_Y + from.y * CELL + (to.y - from.y) * px });
  const pointOf = c => slide(c, c, 0);
  const drawBar = (a, b) =>                           // one straight bar covering two blocks and what's between them
    display.fillRect(Math.min(a.x, b.x), Math.min(a.y, b.y), INK + Math.abs(a.x - b.x), INK + Math.abs(a.y - b.y), 1);

  function drawField() {
    const d = display;
    d.drawRect(FIELD_X - 2, FIELD_Y - 2, FIELD_W + 4, FIELD_H + 4, 1);
    drawScore();
    const R = idiv(INK, 2), ball = pointOf(game.food);   // the food first, so the head slides over it
    d.fillCircle(ball.x + R, ball.y + R, R, 1);
    // The head slides out of body[1] into body[0], and the tail out of body[len] into the last segment.
    const { body } = game, px = slidePx(), last = game.len - 1;
    const nose = slide(body[1], body[0], px);
    drawBar(pointOf(body[1]), nose);
    for (let i = 1; i < last; i++) drawBar(pointOf(body[i]), pointOf(body[i + 1]));
    drawBar(pointOf(body[last]), slide(body[last + 1], body[last], px));
    d.drawPixel(nose.x + R, nose.y + R, 0);           // eye
  }

  // ---- page
  function pressCentre() {
    if (state === "Playing") { state = "Paused"; pausedAt = millis() - lastStep; return; }
    if (state === "Over") game.reset();
    lastStep = millis() - (state === "Paused" ? pausedAt : 0);
    state = "Playing";
  }

  return {
    name: "Snake",
    draw() {
      run();
      if (state === "Ready") gameStartDraw("Snake");
      else if (state === "Playing") drawField();
      else if (state === "Paused") modalBox(["Paused", `Score: ${game.score}`], "Resume");
      else gameOverDraw(game.won() ? "You win!" : "Game over", game.score, best);
    },
    onButton(b) {
      if (b === BTN.CENTRE) pressCentre();
      else if (state !== "Playing") return;
      else if (b === BTN.UP) game.turn(0, -1);
      else if (b === BTN.DOWN) game.turn(0, 1);
      else if (b === BTN.LEFT) game.turn(-1, 0);
      else if (b === BTN.RIGHT) game.turn(1, 0);
    },
    onEnter() {
      best = storeGetSnakeBest();
      saveBest();                                     // last visit may have been left mid-game with Back
      game.reset();
      state = "Ready";
    },
  };
})();
