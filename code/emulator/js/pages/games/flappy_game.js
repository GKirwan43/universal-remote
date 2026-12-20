// The rules of Flappy Bird, without the screen, sound or clock (ui/pages/games/flappy_game).
// Distances are in pixels of the field; y = 0 is the top and y = FIELD_H the ground.
class FlappyGame {
  static FIELD_W = 128;
  static FIELD_H = 46;
  static BIRD_X = 24;
  static BIRD_W = 8;
  static BIRD_H = 6;
  static PIPE_W = 12;
  static PIPE_GAP = 23;
  static PIPE_SPACING = 56;
  static PIPES = 3;
  static SCROLL = 2;                  // per step
  static SUB = 16;                    // y and vy are in 1/16 px
  // In 1/16 px per step. A flap lifts the bird about 7 px.
  static GRAVITY = 6;
  static FLAP_V = -40;
  static FALL_V = 48;                 // top speed falling
  static FIRST_PIPE_X = 140;
  // The gap's highest and lowest position: clear of the score at the top, and leaves a stump at the bottom.
  static GAP_MIN_Y = 10;
  static GAP_MAX_Y = FlappyGame.FIELD_H - FlappyGame.PIPE_GAP - 4;
  score = 0;

  static randomGap() {
    const { GAP_MIN_Y, GAP_MAX_Y } = FlappyGame;
    return GAP_MIN_Y + Math.floor(Math.random() * (GAP_MAX_Y + 1 - GAP_MIN_Y));
  }

  reset() {                           // the bird starts with a flap
    const F = FlappyGame;
    this.pipes = Array.from({ length: F.PIPES }, (_, i) =>
      ({ x: F.FIRST_PIPE_X + i * F.PIPE_SPACING, gapY: F.randomGap() }));
    this.y = idiv(F.FIELD_H - F.BIRD_H, 2) * F.SUB;
    this.score = 0;
    this.flap();
  }
  flap() { this.vy = FlappyGame.FLAP_V; }
  birdY() { return idiv(this.y, FlappyGame.SUB); }
  rising() { return this.vy < 0; }
  onGround() { return this.birdY() >= FlappyGame.FIELD_H - FlappyGame.BIRD_H; }

  moveBird() {
    const F = FlappyGame;
    this.vy = Math.min(this.vy + F.GRAVITY, F.FALL_V);
    this.y = constrain(this.y + this.vy, 0, (F.FIELD_H - F.BIRD_H) * F.SUB);
  }
  hits(p) {
    const F = FlappyGame, y = this.birdY();
    return p.x < F.BIRD_X + F.BIRD_W && p.x + F.PIPE_W > F.BIRD_X &&
      (y < p.gapY || y + F.BIRD_H > p.gapY + F.PIPE_GAP);
  }

  step() {                            // move everything on; false = the bird has hit something
    const F = FlappyGame;
    this.moveBird();
    let hit = this.onGround();
    for (const p of this.pipes) {
      const ahead = p.x + F.PIPE_W > F.BIRD_X;
      p.x -= F.SCROLL;
      if (ahead && p.x + F.PIPE_W <= F.BIRD_X) this.score++;
      if (p.x + F.PIPE_W <= 0) { p.x += F.PIPES * F.PIPE_SPACING; p.gapY = F.randomGap(); }
      hit = hit || this.hits(p);
    }
    return !hit;
  }
  fall() {                            // after a hit: only the bird moves; false = it's on the ground
    this.moveBird();
    return !this.onGround();
  }
}
