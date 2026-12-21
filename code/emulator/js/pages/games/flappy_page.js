// Games > Flappy Bird (ui/pages/games/flappy_page)
const flappyPage = (() => {
  const F = FlappyGame;
  const GROUND_Y = BODY_Y + F.FIELD_H;                // a line, and a row of moving dashes under it
  const SLOW_MS = 40, FAST_MS = 30, SPEEDUP_SCORE = 3;
  const CRASH_MS = 700;                               // at least this long, so a late flap doesn't press "Play again"

  const game = new FlappyGame(), session = new GameSession(BEST_FLAPPY);

  function step() {
    if (session.state === "Ending") {
      if (!game.fall() && session.endingFor(CRASH_MS)) session.over();
      return;
    }
    const before = game.score, alive = game.step();
    if (game.score > before) soundTone(1320, 30);
    if (alive) return;
    session.end(game.score);
    soundTone(220, 250);
  }

  const stepMs = () => Math.max(FAST_MS, SLOW_MS - idiv(game.score, SPEEDUP_SCORE));

  // ---- drawing
  const BIRD_WING_UP = [0x3C, 0x7A, 0x8E, 0xFF, 0x7C, 0x38];
  const BIRD_WING_DOWN = [0x3C, 0x7A, 0xFE, 0x8F, 0x7C, 0x38];
  const LIP_H = 4;                                    // the wide end of a pipe, at the gap

  function drawPipe(p) {
    const d = display, top = BODY_Y + p.gapY, bottom = top + F.PIPE_GAP;
    for (const x of [p.x + 1, p.x + F.PIPE_W - 2]) {
      d.drawFastVLine(x, BODY_Y, p.gapY, 1);
      d.drawFastVLine(x, bottom, GROUND_Y - bottom, 1);
    }
    d.fillRect(p.x, top - LIP_H, F.PIPE_W, LIP_H, 1);
    d.fillRect(p.x, bottom, F.PIPE_W, LIP_H, 1);
  }

  function drawField() {
    const d = display;
    game.pipes.forEach(drawPipe);
    d.drawFastHLine(0, GROUND_Y, SCREEN_W, 1);
    // The dashes follow the pipes. 8 px apart, which divides the pipe spacing, so they never jump.
    for (let x = (game.pipes[0].x & 7) - 8; x < SCREEN_W; x += 8) d.drawFastHLine(x, GROUND_Y + 1, 4, 1);
    d.drawBitmap(F.BIRD_X, BODY_Y + game.birdY(), game.rising() ? BIRD_WING_DOWN : BIRD_WING_UP, F.BIRD_W, F.BIRD_H, 1);
  }

  // ---- page
  const onBack = () => session.pause();               // when not playing, it leaves

  return {
    name: "Flappy Bird", header: "NoStatus",
    onBack,
    draw() {
      if (session.stepDue(stepMs())) step();
      session.drawAgainAt(stepMs());
      if (session.state === "Ready") gameStartDraw("Flappy Bird");
      else if (session.moving()) { drawField(); gameHeaderDraw(game.score); }
      else if (session.state === "Paused") gamePausedDraw(game.score);
      else gameOverDraw("Game over", game.score, session.best);
    },
    onButton(b) {
      if (session.state === "Playing") {
        if (b === BTN.CENTRE || b === BTN.UP) { game.flap(); soundTone(660, 15); }
        else if (b === BTN.DOWN) session.pause();
      } else if (b === BTN.CENTRE && session.state !== "Ending") {
        if (session.state === "Over") game.reset();
        session.play();
      }
    },
    onEnter() {
      session.enter(game.score);
      game.reset();
    },
  };
})();
