// The rules of Snake, without the screen, sound or clock (ui/pages/games/snake_game).
const sameCell = (a, b) => a.x === b.x && a.y === b.y;

class SnakeGame {
  static COLS = 20;
  static ROWS = 7;
  static CELLS = SnakeGame.COLS * SnakeGame.ROWS;
  score = 0;

  // body[0] = head; body[len] = where the tail was before the last step.
  reset() {
    this.len = 3;
    this.body = [4, 3, 2, 1].map(x => ({ x, y: idiv(SnakeGame.ROWS, 2) }));
    this.dir = { x: 1, y: 0 };        // direction of the last step
    this.turns = [];                  // presses waiting for a step each, so a quick U-turn isn't lost
    this.score = 0;
    this.placeFood();
  }
  won() { return this.len === SnakeGame.CELLS; }
  covers(c, count) { return this.body.slice(0, count).some(s => sameCell(s, c)); }

  placeFood() {                       // on a random free cell; there must be one
    const random = n => Math.floor(Math.random() * n);
    do this.food = { x: random(SnakeGame.COLS), y: random(SnakeGame.ROWS) };
    while (this.covers(this.food, this.len));
  }

  step() {                            // move one cell; false = the game is over
    const { body, food } = this;
    if (sameCell(body[0], food)) {    // the head has now slid all the way onto it
      this.score++;
      if (this.won()) return false;   // no room left
      this.placeFood();
    }
    if (this.turns.length) this.dir = this.turns.shift();
    const next = { x: body[0].x + this.dir.x, y: body[0].y + this.dir.y };
    const eat = sameCell(next, this.food);
    // The tail moves out of the way unless the snake grows.
    if (next.x < 0 || next.x >= SnakeGame.COLS || next.y < 0 || next.y >= SnakeGame.ROWS ||
        this.covers(next, eat ? this.len : this.len - 1)) return false;
    body.pop();
    body.unshift(next);
    if (eat) body.push(body[this.len++]);   // the old tail stays, as the new last segment
    return true;
  }

  turn(x, y) {                        // steer from the next step on
    if (this.turns.length === 2) return;
    const from = this.turns[0] || this.dir;
    if ((x !== 0) !== (from.x !== 0)) this.turns.push({ x, y });   // not the same way or straight back
  }
}
