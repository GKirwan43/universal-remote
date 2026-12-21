// Games > Glider, a port of the web game (ui/pages/games/glider_page). Hold Up or Down to steer, hold Centre
// to shoot, Left or Back pauses. While playing, the readouts take the place of the page header.
const gliderPage = (() => {
  const { STEP_MS, STEP_S } = space;
  const CRASH_MS = 1300;                              // the explosion; also so that a late shot doesn't press "Play again"

  const game = new GliderGame(), session = new GameSession(BEST_GLIDER);
  let letGo = false;                                  // of Centre, since the press that started or resumed: that one doesn't shoot

  // ---- playing
  function step() {
    if (session.state === "Ending") {
      game.debris.step(STEP_S, 0, 0);
      if (session.endingFor(CRASH_MS)) { session.over(); spaceMusicPlay("over"); }
      return;
    }
    letGo = letGo || !buttonHeld(BTN.CENTRE);
    const alive = game.step(buttonHeld(BTN.DOWN) - buttonHeld(BTN.UP), letGo && buttonHeld(BTN.CENTRE));
    spaceMusicFollow(game.intensity(), Object.keys(GLIDER_EFFECTS).filter(e => game.on(e)));
    spaceSound(game.takeEvent(), game.coinsNeeded() ? game.coins / game.coinsNeeded() : 0);
    if (alive) return;
    spaceMusicPlay(null);
    session.end(game.score());
  }

  function onBack() {                                 // pauses; when not playing, it leaves
    const paused = session.pause();
    if (paused) spaceMusicPause(); else spaceMusicStop();
    return paused;
  }

  return {
    name: "Glider", header: "NoStatus",
    onBack,
    draw() {
      if (session.stepDue(STEP_MS)) step();
      session.drawAgainAt(STEP_MS);
      if (session.state === "Ready") gameStartDraw("Glider");
      else if (session.moving()) { gliderDrawField(game, session.state === "Playing"); gliderDrawHud(game); }
      else if (session.state === "Paused") gamePausedDraw(game.score());
      else gameOverDraw("Ship destroyed", game.score(), session.best);
    },
    onButton(b) {
      if (session.state === "Playing") {
        if (b === BTN.CENTRE) { letGo = true; game.fire(); }   // at once, so that a quick press isn't missed
        else if (b === BTN.LEFT) onBack();
      } else if (b === BTN.CENTRE && session.state !== "Ending") {
        if (session.state === "Over") game.reset();
        spaceMusicPlay("glider");
        if (session.state !== "Paused") spaceSound(SPACE_EVENTS.indexOf("Launch"));
        letGo = false;
        session.play();
      }
    },
    onEnter() {
      session.enter(game.score());
      game.reset();
      spaceMusicPlay("menu");
    },
  };
})();
