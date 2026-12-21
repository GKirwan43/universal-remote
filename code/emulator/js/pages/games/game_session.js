// What every game's page keeps besides the game itself (ui/pages/games/game_session): where the visit is, the
// clock its steps follow, and the best score.
//
//   Ready -> Playing <-> Paused
//               '-> Ending -> Over -> Playing ...
//
// Ending is for what still moves once the game is over, such as a crash. It also keeps a late press from
// starting the next game. A game without one calls over() straight after end().
class GameSession {
  constructor(bestKey) {
    this.bestKey = bestKey;
    this.state = "Ready";
    this.best = this.lastStep = this.pausedAt = this.endedAt = 0;   // pausedAt: ms into the step
  }

  saveBest(score) {
    if (score <= this.best) return;
    this.best = score;
    storeSetBest(this.bestKey, score);
  }
  enter(lastScore) {                                  // the page opens. lastScore: of the last visit, as that may have been left while paused
    this.best = storeGetBest(this.bestKey);
    this.saveBest(lastScore);
    this.state = "Ready";
  }
  play() {                                            // start or resume
    this.lastStep = millis() - (this.state === "Paused" ? this.pausedAt : 0);
    this.state = "Playing";
  }
  pause() {                                           // false = it isn't playing
    if (this.state !== "Playing") return false;
    this.pausedAt = this.intoStep();
    this.state = "Paused";
    return true;
  }
  end(score) {                                        // saves the score if it is the best
    this.state = "Ending";
    this.endedAt = millis();
    this.saveBest(score);
  }
  over() { this.state = "Over"; }

  moving() { return this.state === "Playing" || this.state === "Ending"; }
  endingFor(ms) { return this.state === "Ending" && millis() - this.endedAt >= ms; }   // has it been ending for that long?
  intoStep() { return millis() - this.lastStep; }     // ms since the last step

  // Call these two on every draw. The second asks for the next one, that far into the step.
  stepDue(stepMs) {
    const now = millis();
    if (!this.moving() || now - this.lastStep < stepMs) return false;
    this.lastStep += stepMs;                          // not `now`: a late frame would slow the game down
    if (now - this.lastStep >= stepMs) this.lastStep = now;   // held up for long: don't rush to catch up
    return true;
  }
  drawAgainAt(ms) {
    if (this.moving()) animRequestFrameIn(Math.max(0, ms - this.intoStep()));
  }
}
