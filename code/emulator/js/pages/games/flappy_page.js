// Games > Flappy Bird (ui/pages/games/flappy_page)
const flappyPage = (() => {
  const F = FlappyGame;
  const GROUND_Y = BODY_Y + F.FIELD_H;                // a line, and a row of moving dashes under it
  const SLOW_MS = 40, FAST_MS = 30, SPEEDUP_SCORE = 3;
  const CRASH_MS = 700;                               // at least this long, so a late flap doesn't press "Play again"

  const game = new FlappyGame();
  let state = "Ready", best = 0, lastStep = 0, pausedAt = 0, crashedAt = 0;

  function saveBest() {
    if (game.score <= best) return;
    best = game.score;
    storeSetBest(BEST_FLAPPY, best);
  }

  function step() {
    if (state === "Crashed") {
      if (!game.fall() && millis() - crashedAt >= CRASH_MS) state = "Over";
      return;
    }
    const before = game.score, alive = game.step();
    if (game.score > before) soundTone(1320, 30);
    if (alive) return;
    state = "Crashed";
    crashedAt = millis();
    saveBest();
    soundTone(220, 250);
  }

  const moving = () => state === "Playing" || state === "Crashed";
  const stepMs = () => Math.max(FAST_MS, SLOW_MS - idiv(game.score, SPEEDUP_SCORE));

  function run() {
    if (!moving()) return;
    const now = millis(), ms = stepMs();
    if (now - lastStep >= ms) {
      lastStep += ms;                                 // not `now`: a late frame would slow the game down
      if (now - lastStep >= ms) lastStep = now;       // held up for long: don't rush to catch up
      step();
    }
    animRequestFrameIn(Math.max(0, stepMs() - (millis() - lastStep)));
  }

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
    // Score, top centre, on a dark box as the pipes pass behind it. The bird never gets there.
    const w = gameScoreWidth(game.score), x = idiv(SCREEN_W - w, 2);
    d.fillRect(x - 2, BODY_Y, w + 4, GAME_SCORE_H + 1, 0);
    gameScoreDraw(game.score, x, BODY_Y);
    d.drawBitmap(F.BIRD_X, BODY_Y + game.birdY(), game.rising() ? BIRD_WING_DOWN : BIRD_WING_UP, F.BIRD_W, F.BIRD_H, 1);
  }

  // ---- page
  function pressCentre() {
    if (state === "Over") game.reset();
    lastStep = millis() - (state === "Paused" ? pausedAt : 0);
    state = "Playing";
  }

  return {
    name: "Flappy Bird",
    draw() {
      run();
      if (state === "Ready") gameStartDraw("Flappy");   // the full name doesn't fit in large text
      else if (moving()) drawField();
      else if (state === "Paused") modalBox(["Paused", `Score: ${game.score}`], "Resume");
      else gameOverDraw("Game over", game.score, best);
    },
    onButton(b) {
      if (state === "Playing") {
        if (b === BTN.CENTRE || b === BTN.UP) { game.flap(); soundTone(660, 15); }
        else if (b === BTN.DOWN) { state = "Paused"; pausedAt = millis() - lastStep; }
      }
      else if (b === BTN.CENTRE && state !== "Crashed") pressCentre();
    },
    onEnter() {
      best = storeGetBest(BEST_FLAPPY);
      saveBest();                                     // last visit may have been left mid-game with Back
      game.reset();
      state = "Ready";
    },
  };
})();
