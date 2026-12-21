// Games > Box Blaster, a port of the game on the web site's home page (ui/pages/games/blaster_page). Hold the
// arrows to fly, hold Centre to shoot at the marked target, Back pauses. While playing, the readouts take the
// place of the page header.
const blasterPage = (() => {
  const { STEP_MS } = space;
  const ENDING_MS = 1300;                             // the end of a round; also so that a late shot doesn't press "Play again"

  const game = new BlasterGame(), session = new GameSession(BEST_BLASTER);
  let letGo = false;                                  // of Centre, since the press that started or resumed: that one doesn't shoot

  // ---- playing
  function step() {
    letGo = letGo || !buttonHeld(BTN.CENTRE);
    game.step(buttonHeld(BTN.RIGHT) - buttonHeld(BTN.LEFT), buttonHeld(BTN.DOWN) - buttonHeld(BTN.UP), letGo && buttonHeld(BTN.CENTRE));
    spaceSound(game.takeEvent());
    if (session.state === "Ending") {
      if (session.endingFor(ENDING_MS)) { session.over(); spaceMusicPlay("over"); }
      return;
    }
    spaceMusicFollow(game.intensity());
    if (!game.over()) return;
    spaceMusicPlay(null);
    session.end(game.score);
  }

  function onBack() {                                 // pauses; when not playing, it leaves
    const paused = session.pause();
    if (paused) spaceMusicPause(); else spaceMusicStop();
    return paused;
  }

  return {
    name: "Box Blaster", header: "NoStatus",
    onBack,
    draw() {
      if (session.stepDue(STEP_MS)) step();
      session.drawAgainAt(STEP_MS);
      if (session.state === "Ready") gameStartDraw("Box Blaster");
      else if (session.moving()) { blasterDrawField(game); blasterDrawHud(game); }
      else if (session.state === "Paused") gamePausedDraw(game.score);
      else gameOverDraw(game.lives ? "Time's up" : "Ship destroyed", game.score, session.best);
    },
    onButton(b) {
      if (b !== BTN.CENTRE || session.state === "Ending") return;
      if (session.state === "Playing") { letGo = true; game.fire(); return; }   // at once, so that a quick press isn't missed
      if (session.state === "Over") game.reset();
      spaceMusicPlay("blaster");
      if (session.state !== "Paused") spaceSound(SPACE_EVENTS.indexOf("RoundStart"));
      letGo = false;
      session.play();
    },
    onEnter() {
      session.enter(game.score);
      game.reset();
    },
  };
})();
