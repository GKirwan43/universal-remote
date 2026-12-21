// Games > Snake (ui/pages/games/snake_page)
const snakePage = (() => {
  const CELL = 6, INK = CELL - 1;
  const FIELD_W = SnakeGame.COLS * CELL - 1, FIELD_H = SnakeGame.ROWS * CELL - 1;   // the cells, without the wall
  const FIELD_X = idiv(SCREEN_W - FIELD_W, 2), FIELD_Y = BODY_Y + idiv(BODY_H - FIELD_H, 2);
  const SLOW_MS = 210, FAST_MS = 110, SPEEDUP_MS = 3;

  const game = new SnakeGame(), session = new GameSession(BEST_SNAKE);

  function step() {
    const before = game.score, alive = game.step();
    if (game.score > before) soundTone(1320, 30);
    if (alive) return;
    session.end(game.score);
    session.over();
    soundTone(220, 250);
  }

  const stepMs = () => Math.max(FAST_MS, SLOW_MS - game.score * SPEEDUP_MS);

  // The snake moves a cell per step but is drawn gliding there a pixel at a time: how far into the
  // current step it is, 0..CELL px.
  const slidePx = () => Math.min(CELL, idiv(session.intoStep() * CELL, stepMs()));

  // ---- drawing
  // `px` of the way from a cell to the one next to it.
  const slide = (from, to, px) =>
    ({ x: FIELD_X + from.x * CELL + (to.x - from.x) * px, y: FIELD_Y + from.y * CELL + (to.y - from.y) * px });
  const pointOf = c => slide(c, c, 0);
  const drawBar = (a, b) =>                           // one straight bar covering two blocks and what's between them
    display.fillRect(Math.min(a.x, b.x), Math.min(a.y, b.y), INK + Math.abs(a.x - b.x), INK + Math.abs(a.y - b.y), 1);

  function drawField() {
    const d = display;
    d.drawRect(FIELD_X - 2, FIELD_Y - 2, FIELD_W + 4, FIELD_H + 4, 1);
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
  const onBack = () => session.pause();               // when not playing, it leaves
  function pressCentre() {                            // pauses too
    if (session.pause()) return;
    if (session.state === "Over") game.reset();
    session.play();
  }

  return {
    name: "Snake", header: "NoStatus",
    onBack,
    draw() {
      if (session.stepDue(stepMs())) step();
      session.drawAgainAt(Math.ceil((slidePx() + 1) * stepMs() / CELL));   // when the snake is due to move a pixel
      if (session.state === "Ready") gameStartDraw("Snake");
      else if (session.moving()) { drawField(); gameHeaderDraw(game.score); }
      else if (session.state === "Paused") gamePausedDraw(game.score);
      else gameOverDraw(game.won() ? "You win!" : "Game over", game.score, session.best);
    },
    onButton(b) {
      if (b === BTN.CENTRE) pressCentre();
      else if (session.state !== "Playing") return;
      else if (b === BTN.UP) game.turn(0, -1);
      else if (b === BTN.DOWN) game.turn(0, 1);
      else if (b === BTN.LEFT) game.turn(-1, 0);
      else if (b === BTN.RIGHT) game.turn(1, 0);
    },
    onEnter() {
      session.enter(game.score);
      game.reset();
    },
  };
})();
