// The rules of Box Blaster, without the screen, sound or clock (ui/pages/games/blaster_game). A port of the
// game on the web site's home page: score as much as you can in 45 seconds by shooting the boxes that drift
// about. Red ships shoot back, and rocks drift through. Distances are in the web game's units (see
// space_common), from the top-left corner of the field; times are in seconds.
//
// There, the ship follows the mouse and shoots where you click. Here the ship is flown with the arrows, and
// shoots the way it was last flown: at what is nearest within AIM_CONE of there, or straight on.
const BlasterGame = (() => {
  const { rnd, chance, passes, length, smooth, meet, UNITS, STEP_S: DT } = space;
  const W = SCREEN_W * UNITS, H = BODY_H * UNITS;
  const BOXES = 5, ROCKS = 12, ENEMIES = 3, SHOTS = 8, BULLETS = 12, LIVES = 3, ROUND_S = 45, COMBO_S = 2.5, FLASH_S = 0.1;

  // ---- ship. GRIP: how quickly it gets to its speed, and stops. EDGE: how near it gets to the sides.
  const SPEED = 800, GRIP = 8, SHIP_R = 30, EDGE = 60, TURN = 12, SAFE_S = 1.6;
  // ---- gun
  const SHOT_SPEED = 2200, SHOT_LIFE = 1, SHOT_R = 10, COOLDOWN = 0.2, AIM_CONE = 0.64 /* cos of 50 degrees */, COMBO_STEP = 3, COMBO_MAX = 5;
  // ---- boxes: big ones take two hits
  const BOX_MIN = 42, BOX_MAX = 84, BOX_BIG = 65, BOX_SPEED = 45, BOX_FADE = 0.4, BOX_DELAY = 0.4, BOX_SMALLEST = 0.25;
  const BOX_POINTS = 10, BIG_BOX_POINTS = 20, HIT_POINTS = 5;
  // ---- what it's up against comes faster as the round goes on: by this much at the end
  const PACE_END = 1.6;
  // ---- rocks: one destroys the ship outright
  const ROCKS_AT_ONCE = 6;
  // ---- enemies
  const ENEMY_R = 40, ENEMY_STAYS = 14, BULLET_SPEED = 750, BULLET_R = 8, ENEMY_HITS = 2, ENEMY_POINTS = 50;

  // `angle`, turned part of the way to the direction (x, y).
  function turned(angle, x, y, part) {
    const off = Math.atan2(y, x) - angle;
    return angle + Math.atan2(Math.sin(off), Math.cos(off)) * Math.min(part, 1);
  }
  const canBeHit = b => !b.gone && b.age > BOX_FADE / 2;

  return class BlasterGame extends SpaceGame {
    static W = W;
    static H = H;
    static ROCKS = ROCKS;
    static COMBO_S = COMBO_S;
    static FLASH_S = FLASH_S;

    constructor() { super(); this.reset(); }

    reset() {
      super.reset();
      this.x = W / 2;
      this.y = H * 0.7;
      this.vx = this.vy = 0;
      this.faceX = this.time = this.sinceFlash = this.safe = 0;   // face: the way it was last flown
      this.faceY = -1;
      this.angle = -Math.PI / 2;
      this.timeLeft = ROUND_S;
      this.lives = LIVES;                             // 0 = destroyed
      this.score = this.combo = this.comboLeft = this.cooldown = 0;
      this.rockIn = 1;
      this.enemyIn = 2;
      this.target = null;                             // what the gun is aimed at
      this.enemies = []; this.shots = []; this.bullets = [];
      this.boxes = [];
      for (let i = 0; i < BOXES; i++) this.boxes.push(this.newBox(0));
    }

    over() { return this.lives === 0 || this.timeLeft <= 0; }
    multiplier() { return this.combo ? Math.min(1 + idiv(this.combo - 1, COMBO_STEP), COMBO_MAX) : 1; }
    pace() { return PACE_END + (1 - PACE_END) * this.timeLeft / ROUND_S; }   // how much faster everything comes than at the start
    // How much is going on, 0..1, for the music.
    intensity() { return 0.25 + 0.5 * (1 - this.timeLeft / ROUND_S) + 0.08 * this.enemies.length; }
    award(x, y, points) { this.score += points; this.debris.label(x, y, points); }

    end() {                                           // out of time, or lives
      this.sinceFlash = 0;
      this.target = null;
      if (this.lives) return;
      this.debris.burst(this.x, this.y, 100, SpaceDebris.CHIPS, 500, 0);
      this.happened("Destroyed");
    }

    // ---- ship
    fly(steerX, steerY) {
      const len = length(steerX, steerY);
      if (len) { this.faceX = steerX / len; this.faceY = steerY / len; }
      const speed = len ? SPEED : 0;
      this.vx += (this.faceX * speed - this.vx) * GRIP * DT;
      this.vy += (this.faceY * speed - this.vy) * GRIP * DT;
      this.x = constrain(this.x + this.vx * DT, EDGE, W - EDGE);
      this.y = constrain(this.y + this.vy * DT, EDGE, H - EDGE);
    }

    aim() {
      const old = this.target;
      let best = Infinity;
      this.target = null;
      const consider = (x, y, r, weight) => {         // weight: how much further away it counts as
        if (x < 0 || x > W || y < 0 || y > H) return;
        const dx = x - this.x, dy = y - this.y, d = length(dx, dy) + 1;
        const ahead = (dx * this.faceX + dy * this.faceY) / d;
        if (ahead < AIM_CONE) return;                 // four directions cover all around
        let cost = d * weight * (1.8 - ahead);
        if (old && length(x - old.x, y - old.y) < 40) cost *= 0.7;   // stays on what it was on, unless there's much better
        if (cost < best) { best = cost; this.target = { x, y, r }; }
      };
      for (const b of this.boxes) if (canBeHit(b)) consider(b.x, b.y, b.size, 1);
      for (const e of this.enemies) consider(e.x, e.y, ENEMY_R, 0.8);
      for (const r of this.rocks) consider(r.x, r.y, r.r, length(r.x - this.x, r.y - this.y) < 330 ? 0.6 : 4);   // worth nothing: only when close
      const t = this.target;
      this.angle = t ? turned(this.angle, t.x - this.x, t.y - this.y, TURN * DT) : turned(this.angle, this.faceX, this.faceY, TURN * DT);
    }

    fire() {                                          // one shot, if the gun is ready
      if (this.cooldown > 0 || this.over() || this.shots.length >= SHOTS) return;
      let dx = this.faceX, dy = this.faceY;
      if (this.target) {
        const len = length(this.target.x - this.x, this.target.y - this.y) + 0.01;
        dx = (this.target.x - this.x) / len;
        dy = (this.target.y - this.y) / len;
      }
      this.shots.push({ x: this.x, y: this.y, vx: dx * SHOT_SPEED, vy: dy * SHOT_SPEED, life: SHOT_LIFE });
      this.cooldown = COOLDOWN;
      this.happened("Shot");
    }

    // ---- shots
    shotHits(s, fromX, fromY) {                       // did it hit something on its way here?
      const hits = (o, r) => passes(fromX, fromY, s.x, s.y, o.x, o.y, r + SHOT_R);
      const rock = this.rocks.find(r => hits(r, r.r * SpaceRock.HIT));
      if (rock) { this.breakRock(rock, s.vx, s.vy); return true; }
      const enemy = this.enemies.find(e => hits(e, ENEMY_R));
      if (enemy) {
        if (--enemy.hitsLeft) {
          this.debris.sparks(enemy.x, enemy.y, 6, 280, 0);
          this.happened("Pop");
          return true;
        }
        this.enemies = this.enemies.filter(e => e !== enemy);
        this.debris.burst(enemy.x, enemy.y, ENEMY_R * 2, 24, 420, 0);
        this.award(enemy.x, enemy.y, ENEMY_POINTS);
        this.happened("Blast");
        return true;
      }
      const box = this.boxes.find(b => canBeHit(b) && hits(b, b.size));
      if (!box) return false;
      if (--box.hitsLeft) {
        box.kick = 1;
        this.award(box.x, box.y, HIT_POINTS);
        this.debris.sparks(s.x, s.y, 6, 280, 0);
        this.happened("Pop");
        return true;
      }
      const big = box.size > BOX_BIG;
      box.gone = 0.001;
      this.combo++;
      this.comboLeft = COMBO_S;
      this.award(box.x, box.y, (big ? BIG_BOX_POINTS : BOX_POINTS) * this.multiplier());
      this.debris.burst(box.x, box.y, box.size, 12, 320, 0);
      this.happened(big ? "BigRock" : "SmallRock");
      return true;
    }

    moveShots() {
      for (const s of this.shots) {
        const fromX = s.x, fromY = s.y;
        s.x += s.vx * DT;
        s.y += s.vy * DT;
        s.life -= DT;
        if (this.shotHits(s, fromX, fromY)) s.life = 0;
        else if (s.x < 0 || s.x > W || s.y < 0 || s.y > H) { s.life = 0; this.combo = 0; }   // a miss: that ends the combo
      }
      this.shots = this.shots.filter(s => s.life > 0);
    }

    // ---- boxes and rocks
    // age: since it began to appear; below 0 = not yet there. gone: since it was destroyed; 0 = it isn't.
    // kick: 1..0 after a hit that didn't destroy it. size: half its width.
    newBox(age) {
      const size = rnd(BOX_MIN, BOX_MAX), way = rnd(0, 2 * Math.PI), speed = rnd(BOX_SPEED / 3, BOX_SPEED);
      let x, y;
      for (let i = 0; i < 8; i++) {                   // away from the ship and the other boxes, if there's room
        x = rnd(size, W - size);
        y = rnd(size, H - size);
        if (length(x - this.x, y - this.y) > 250 && this.boxes.every(o => o.gone || length(x - o.x, y - o.y) >= size + o.size + 40)) break;
      }
      return { x, y, vx: Math.cos(way) * speed, vy: Math.sin(way) * speed, size, turn: rnd(0, 2 * Math.PI), tilt: rnd(0, 2 * Math.PI),
        turnSpeed: rnd(-0.8, 0.8), tiltSpeed: rnd(-0.8, 0.8), age, gone: 0, kick: 0, hitsLeft: size > BOX_BIG ? 2 : 1 };
    }
    static boxScale(b) {                              // of its size: it grows, shrinks and swells
      if (b.age <= 0) return 0;
      const s = smooth(Math.min(b.age / BOX_FADE, 1)) * (1 - smooth(Math.min(b.gone / BOX_FADE, 1)));
      return s <= 0 ? 0 : (BOX_SMALLEST + (1 - BOX_SMALLEST) * s) * (1 + 0.25 * b.kick + 0.06 * Math.sin(b.age));
    }

    moveBoxes() {
      this.boxes.forEach((b, i) => {
        b.age += DT;
        b.kick = Math.max(b.kick - 5 * DT, 0);
        const spin = b.gone ? 5 : 1;
        b.turn += b.turnSpeed * spin * DT;
        b.tilt += b.tiltSpeed * spin * DT;
        if (b.gone) {
          b.gone += DT;
          if (b.gone >= BOX_FADE) this.boxes[i] = this.newBox(-BOX_DELAY);
          return;
        }
        b.x += b.vx * DT;
        b.y += b.vy * DT;
        if (b.x < b.size) b.vx = Math.abs(b.vx);
        if (b.y < b.size) b.vy = Math.abs(b.vy);
        if (b.x > W - b.size) b.vx = -Math.abs(b.vx);
        if (b.y > H - b.size) b.vy = -Math.abs(b.vy);
      });
    }

    moveRocks() {                                     // they drift in from the sides, and out at the other
      this.rockIn -= DT;
      if (!this.over() && this.rockIn <= 0 && this.rocks.length < ROCKS_AT_ONCE) {
        this.rockIn = rnd(1, 2.4) / this.pace();
        const R = SpaceRock, small = chance(0.3), left = chance(0.5), spin = small ? 1.5 : 0.6;
        const r = small ? rnd(R.SMALL_MIN, R.SMALL_MAX) : rnd(R.BIG_MIN, R.BIG_MAX);
        this.addRock(new SpaceRock(left ? -r : W + r, H * rnd(0.12, 0.88), rnd(110, 230) * this.pace() * (left ? 1 : -1), rnd(-15, 15), r, rnd(-spin, spin)));
      }
      this.rocks = this.rocks.filter(r => {
        r.x += r.vx * DT;
        r.y += r.vy * DT;
        r.angle += r.spin * DT;
        if (r.x < -r.r * 2 || r.x > W + r.r * 2 || r.y < -r.r * 2 || r.y > H + r.r * 2) return false;
        if (!this.over() && length(r.x - this.x, r.y - this.y) < r.r * SpaceRock.HIT + SHIP_R * 0.7) { this.lives = 0; this.end(); }
        return true;
      });
    }

    // ---- enemies: they come in from the top, move about up there shooting at the ship, and leave after a while
    moveEnemies() {
      const wander = e => { e.toX = W * rnd(0.1, 0.9); e.toY = H * rnd(0.12, 0.45); e.moveIn = rnd(3, 5); };
      this.enemyIn -= DT;
      if (!this.over() && this.enemyIn <= 0 && this.enemies.length < ENEMIES) {
        this.enemyIn = rnd(4, 6.5) / this.pace();
        const e = { hitsLeft: ENEMY_HITS, x: W * rnd(0.15, 0.85), y: -40, vx: 0, vy: 0, angle: Math.PI / 2, age: 0, fireIn: 1.6 };
        wander(e);
        this.enemies.push(e);
        this.happened("Warning");
      }
      this.enemies = this.enemies.filter(e => {
        e.age += DT;
        e.moveIn -= DT;
        const leaving = e.age > ENEMY_STAYS || this.over();
        if (leaving) { e.toX = e.x; e.toY = -140; }
        else if (e.moveIn <= 0) wander(e);
        e.vx += ((e.toX - e.x) * 14 - e.vx * 6) * DT;
        e.vy += ((e.toY - e.y) * 14 - e.vy * 6) * DT;
        e.x += e.vx * DT;
        e.y += e.vy * DT;
        if (leaving && e.y < -60) return false;
        e.angle = turned(e.angle, this.x - e.x, this.y - e.y, 6 * DT);
        e.fireIn -= DT;
        if (!leaving && e.fireIn <= 0 && e.y >= 30 && this.bullets.length < BULLETS) {
          const at = e.angle + rnd(-0.08, 0.08);
          this.bullets.push({ x: e.x + Math.cos(e.angle) * ENEMY_R, y: e.y + Math.sin(e.angle) * ENEMY_R,
            vx: Math.cos(at) * BULLET_SPEED, vy: Math.sin(at) * BULLET_SPEED, life: 4 });
          e.fireIn = rnd(0.9, 1.7) / this.pace();
          this.happened("EnemyShot");
        }
        return true;
      });
    }

    moveBullets() {
      for (const b of this.bullets) {
        const fromX = b.x, fromY = b.y;
        b.x += b.vx * DT;
        b.y += b.vy * DT;
        b.life -= DT;
        if (b.x < 0 || b.x > W || b.y < 0 || b.y > H) { b.life = 0; continue; }
        // One of the ship's shots stops it.
        const shot = this.shots.find(s => s.life > 0 && meet(s, b, SHOT_R * 2.5));
        if (shot) {
          shot.life = b.life = 0;
          this.debris.sparks(b.x, b.y, 8, 220, 0);
          this.happened("Pop");
          continue;
        }
        const rock = this.rocks.find(r => passes(fromX, fromY, b.x, b.y, r.x, r.y, r.r * SpaceRock.HIT + BULLET_R));
        if (rock) { b.life = 0; this.breakRock(rock, b.vx, b.vy); continue; }
        // Boxes don't stop it.
        if (this.over() || this.safe > 0 || !passes(fromX, fromY, b.x, b.y, this.x, this.y, SHIP_R + BULLET_R)) continue;
        b.life = 0;
        this.safe = SAFE_S;
        if (--this.lives === 0) { this.end(); continue; }
        this.debris.sparks(this.x, this.y, 10, 280, 0);
        this.happened("Saved");
      }
      this.shots = this.shots.filter(s => s.life > 0);
      this.bullets = this.bullets.filter(b => b.life > 0);
    }

    // steer: -1, 0 or 1. Goes on after the end, without the ship.
    step(steerX, steerY, firing) {
      this.time += DT;
      this.sinceFlash += DT;
      if (!this.over()) {
        this.timeLeft = Math.max(this.timeLeft - DT, 0);
        if (this.timeLeft <= 0) this.end();
      }
      if (!this.over()) {
        this.safe = Math.max(this.safe - DT, 0);
        this.cooldown = Math.max(this.cooldown - DT, 0);
        this.comboLeft = Math.max(this.comboLeft - DT, 0);
        if (!this.comboLeft) this.combo = 0;
        this.fly(steerX, steerY);
        this.aim();
        if (firing) this.fire();
      }
      this.moveShots();
      this.moveBoxes();
      this.moveRocks();
      this.moveEnemies();
      this.moveBullets();
      this.debris.step(DT, 0, 0);
    }
  };
})();
