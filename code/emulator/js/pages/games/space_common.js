// What the rules of the two space games, Glider and Box Blaster, share (ui/pages/games/space_common). Neither
// game knows the other: what both need is in the space_* files. Both are ports of web games, and keep their
// units, UNITS to a pixel here, so that their speeds and spacings carry over. Times are in seconds.
const space = (() => {
  const STEP_MS = 36, rnd = (from, to) => from + (to - from) * Math.random();
  return {
    UNITS: 14, STEP_MS, STEP_S: STEP_MS / 1000,
    rnd,
    chance: p => Math.random() < p,                   // true this often, 0..1
    length: Math.hypot,
    smooth: t => t * t * (3 - 2 * t),                 // 0..1, starting and ending gently
    // Does the way from (x0, y0) to (x1, y1) pass within r of (cx, cy)? Shots move too far in a step to
    // look only at where they end up.
    passes(x0, y0, x1, y1, cx, cy, r) {
      const dx = x1 - x0, dy = y1 - y0, len2 = dx * dx + dy * dy;
      const t = len2 > 0 ? constrain(((cx - x0) * dx + (cy - y0) * dy) / len2, 0, 1) : 0;
      return (x0 + dx * t - cx) ** 2 + (y0 + dy * t - cy) ** 2 < r * r;
    },
    // Did two shots pass within r of each other in the step both have just made? Both move, so: the way of
    // one as seen from the other.
    meet(a, b, r) {
      const x = a.x - b.x, y = a.y - b.y;
      return space.passes(x - (a.vx - b.vx) * space.STEP_S, y - (a.vy - b.vy) * space.STEP_S, x, y, 0, 0, r);
    },
  };
})();

// What can happen in a step, for the sounds; the most important last.
const SPACE_EVENTS = ["None", "Shot", "RapidShot", "Pop", "EnemyShot", "SmallRock", "BigRock", "Coin", "Thaw", "Freeze", "Boost", "Warning",
  "GotShield", "GotRapid", "GotRepel", "GotLife", "AmmoUp", "Blast", "Saved", "Launch", "RoundStart", "Destroyed"];   // Launch and RoundStart are the pages'

class SpaceRock {
  // A shot splits a big one in two, and destroys a small one.
  static BIG_MIN = 45;
  static BIG_MAX = 65;
  static SMALL_MIN = 26;
  static SMALL_MAX = 34;
  static HIT = 0.85;                                  // of its size, for hitting things

  constructor(x, y, vx, vy, r, spin) {                // turned and shaped at random
    Object.assign(this, { x, y, vx, vy, r, spin, angle: space.rnd(0, 2 * Math.PI), shape: Math.floor(Math.random() * 256) });
  }
  big() { return this.r > SpaceRock.SMALL_MAX; }
  half(dirX, dirY, side) {                            // the two, side -1 and 1, fly apart either side of (dirX, dirY)
    const APART = 150, { x, y, vx, vy, r } = this;    // per second
    return new SpaceRock(x - dirY * side * r * 0.8, y + dirX * side * r * 0.8,
      vx + (dirX * 0.3 - dirY * side) * APART, vy + (dirY * 0.3 + dirX * side) * APART,
      space.rnd(SpaceRock.SMALL_MIN, SpaceRock.SMALL_MAX), space.rnd(-1.5, 1.5));
  }
}

// What both games are built on. A game sets the static ROCKS: the most it can have at once.
class SpaceGame {
  reset() {
    this.debris = new SpaceDebris();
    this.rocks = [];
    this.event = 0;
  }
  happened(name) { this.event = Math.max(this.event, SPACE_EVENTS.indexOf(name)); }
  takeEvent() { const e = this.event; this.event = 0; return e; }     // the most important one since the last call

  addRock(rock) {
    if (this.rocks.length < this.constructor.ROCKS) this.rocks.push(rock);
  }
  // Bursts a rock hit by something flying at (byVx, byVy). A big one leaves two halves, flying apart either
  // side of that; not if it is (0, 0).
  breakRock(rock, byVx, byVy) {
    const big = rock.big(), speed = space.length(byVx, byVy);
    this.rocks = this.rocks.filter(r => r !== rock);
    this.debris.burst(rock.x, rock.y, rock.r, big ? 12 : 7, rock.r * 6, 0);
    this.happened(big ? "BigRock" : "SmallRock");
    if (big && speed) for (const side of [-1, 1]) this.addRock(rock.half(byVx / speed, byVy / speed, side));
  }
}
