// The rules of Glider, without the screen, sound or clock (ui/pages/games/glider_game). A port of the
// web game of the same name.
//
// Distances are in the web game's units (see space_common); what would be too small to see at that scale is a
// little bigger. Times are in seconds.
// The ship stays at one place on the screen, and flies right through a world that is made up ahead of it.

// Things that last a while: seconds, and the name shown. The first four are also the power-ups. life and ammo
// are only announced; saved is the time nothing can hurt the ship after an extra life has been used.
const GLIDER_EFFECTS = {
  shield: { s: 7, name: "SHIELD" }, rapid: { s: 4, name: "RAPID FIRE" }, repel: { s: 5, name: "REPEL" },
  life: { s: 1.6, name: "EXTRA LIFE" }, boost: { s: 1.6, name: "BOOST" }, ammo: { s: 1.6, name: "MORE AMMO" },
  freeze: { s: 2.5, name: "GUN FROZEN" }, saved: { s: 2, name: "SAVED!" },
};

const GliderGame = (() => {
  const { rnd, chance, passes, length, meet, UNITS, STEP_S: DT } = space, SHIP_PX = 20;
  const BEHIND = SHIP_PX * UNITS, AHEAD = (SCREEN_W - SHIP_PX) * UNITS, HALF_H = BODY_H / 2 * UNITS;
  const SUNS = 3, ROCKS = 10, SHOTS = 12, BULLETS = 6, COINS = 6, UNITS_PER_POINT = 50;

  // ---- ship
  const CRUISE = 950, DRAG = 0.58, THRUST = 0.545, OVERSPEED = 1.15, REDIRECT = 9;
  const MAX_ANGLE = 1, TURN = 4.5, LEVEL_OUT = 6, SHIP_R = 26, SHIP_WALL_R = 32, DRIFT_KEPT = 0.35;
  // ---- gun
  const SHOT_SPEED = 2000, SHOT_LIFE = 0.76, SHOT_R = 10, COOLDOWN = 0.1, RAPID_COOLDOWN = 0.07;
  const AMMO_DRAIN = 0.5, AMMO_REGEN = 0.3, COMBO_STEP = 2, COMBO_MAX = 5, COMBO_S = 1.5;
  // ---- how it gets harder, in distance flown. The last stretch of every period is calm.
  const FULL_DIFFICULTY = 90000, RAIDERS_FROM = 13000, SUNS_FROM = 18000, PLANETS_FROM = 32000;
  const REST_FROM = 22000, REST_PERIOD = 16000, REST_LENGTH = 3000;
  // ---- rocks
  const ROCKS_START = 2, ROCKS_END = 5, { BIG_MIN, BIG_MAX, HIT: ROCK_HIT } = SpaceRock;
  const ROCK_SPACING = 750, ROCK_SPREAD = 160, ROCK_PULL = 0.15, ROCK_POINTS = 100;
  // ---- suns and planets
  const SUN_MIN = 70, SUN_MAX = 150, SUN_PULL = 20, SUN_RANGE = 4.5;
  const PLANET_MIN = 40, PLANET_MAX = 70, PLANET_PULL = 80, PLANET_RANGE = 7;
  const BODY_HIT = 0.9, PLANET_HITS = 5, PLANET_POINTS = 4, OPEN_WIDTH = 1.7, OPEN_CHANCE = 0.75;
  // ---- pickups
  const COIN_R = 28, COIN_GAP = 110, POWER_UP_R = 60, ICE_MIN = 60, ICE_MAX = 230, ICE_CHANCE = 0.7;
  const BOOST_HALF_LENGTH = 130, BOOST_HALF_WIDTH = 70, BOOST_KICK = 550, BOOST_PUSH = 3000, BOOST_SPEED = 0.4, BOOST_FADE = 0.6;
  const COINS_NEEDED = [8, 12, 16, 20, 24];
  // ---- raider
  const RAIDER_R = 30, RAIDER_LEAD = 250, RAIDER_SPEED = 600, RAIDER_WEAVE = 40, RAIDER_POINTS = 300;
  const ORBIT_X = 800, ORBIT_RX = 110, ORBIT_RY = 180, BULLET_SPEED = 900, BULLET_LIFE = 2.2, BULLET_R = 8;
  // ---- repel
  const REPEL_R = 165, REPEL_SLOW_ZONE = 120, REPEL_BRAKE = 25, REPEL_SLIDE = 0.45;

  // What is placed along the track: one per `spacing` on average, none before `from`, `lead` ahead of the
  // ship. Suns go first, as they can't move out of the way of anything else.
  const LEAD = AHEAD + 300, PLACE_TRIES = 8, PLACE_GAP = 24;
  const PLACING = {
    sun: { spacing: 2400, from: SUNS_FROM, lead: AHEAD + 1200 }, ice: { spacing: 8000, from: 5000, lead: LEAD },
    pad: { spacing: 6000, from: 900, lead: LEAD }, powerUp: { spacing: 15000, from: 6000, lead: LEAD },
    coinLine: { spacing: 9000, from: 3000, lead: LEAD },
  };

  const within = (dx, dy, r) => dx * dx + dy * dy < r * r;
  const approach = (v, to, by) => v < to ? Math.min(v + by, to) : Math.max(v - by, to);
  const resting = x => x >= REST_FROM && (x - REST_FROM) % REST_PERIOD > REST_PERIOD - REST_LENGTH;

  return class GliderGame extends SpaceGame {
    static ROCKS = ROCKS;
    static SHIP_PX = SHIP_PX;
    static REPEL_R = REPEL_R;
    static BOOST_HALF_LENGTH = BOOST_HALF_LENGTH;
    static COMBO_S = COMBO_S;

    constructor() { super(); this.reset(); }

    reset() {
      super.reset();
      this.track = new GliderTrack(Math.floor(Math.random() * 0x7FFFFFFF));
      this.x = 0;
      this.y = this.track.mid(0);
      this.vx = this.vy = this.driftX = this.driftY = this.angle = 0;   // angle: of the nose; positive = down
      this.time = this.furthest = 0;
      this.bonus = this.combo = this.coins = this.ammoTier = 0;
      this.comboLeft = this.cooldown = 0;
      this.ammo = 1;
      this.extraLife = this.onPad = false;
      this.left = {}; this.startedAt = {};
      for (const e in GLIDER_EFFECTS) this.left[e] = this.startedAt[e] = 0;
      this.suns = Array(SUNS).fill(null);
      this.bodies = [];                               // the suns and planets around, where they are now
      this.shots = []; this.bullets = [];
      this.raider = null;
      this.raiderIn = 4;
      this.ice = this.pad = this.powerUp = null;      // one of each is enough: they are far apart
      this.coinLine = [];
      this.cell = {}; this.nextX = {};
      for (const k in PLACING) this.cell[k] = this.nextX[k] = 0;
      this.placeAhead();
    }

    score() { return Math.floor(this.furthest / UNITS_PER_POINT) + this.bonus; }
    on(e) { return this.left[e] > 0; }
    fraction(e) { return this.left[e] / GLIDER_EFFECTS[e].s; }          // of its time left, 1..0
    multiplier() { return Math.min(1 + idiv(this.combo, COMBO_STEP), COMBO_MAX); }
    ammoCap() { return 1 + 0.25 * this.ammoTier; }
    coinsNeeded() { return COINS_NEEDED[this.ammoTier] || 0; }          // for the next tier; 0 when there are no more
    padY(x) { return this.pad.y + this.track.mid(x) - this.track.mid(this.pad.x); }   // the lane bends with the track
    progress() { return Math.min(this.furthest / FULL_DIFFICULTY, 1); }
    intensity() {                                     // how much is going on, 0..1, for the music
      return Math.min(0.55 + 0.25 * this.progress() + (this.raider ? 0.12 : 0) + (this.on("boost") ? 0.08 : 0), 1);
    }
    latestEffect() {                                  // the last one to start that is still on
      let latest = null;
      for (const e in GLIDER_EFFECTS)
        if (this.on(e) && (!latest || this.startedAt[e] >= this.startedAt[latest])) latest = e;
      return latest;
    }
    start(e) { this.left[e] = GLIDER_EFFECTS[e].s; this.startedAt[e] = this.time; }

    award(x, y, points) {
      points *= this.multiplier();
      this.bonus += points;
      this.combo++;
      this.comboLeft = COMBO_S;
      this.debris.label(x, y, points);
    }

    // ---- placing things ahead
    isClear(x, y, r) {                                // of everything placed so far
      r += PLACE_GAP;
      const hits = (o, size) => o && within(o.x - x, o.y - y, size + r);
      return !(this.suns.some(s => s && hits(s, s.r)) || (this.ice && hits(this.ice, this.ice.r)) ||
        (this.pad && Math.abs(this.pad.x - x) < BOOST_HALF_LENGTH + r && Math.abs(this.padY(x) - y) < BOOST_HALF_WIDTH + r) ||
        hits(this.powerUp, POWER_UP_R) || this.coinLine.some(c => hits(c, COIN_R)));
    }
    across(x, margin) {                               // a random height, at least `margin` from the walls
      const { top, bottom } = this.track.walls(x);
      return rnd(top + margin, Math.max(bottom - margin, top + margin));
    }

    // On a wall, half sunk in it, so you see what its planets circle; on a wide stretch maybe out in the open.
    placeSun(x) {
      const slot = this.cell.sun % SUNS;              // the oldest is far behind by now
      this.suns[slot] = null;
      if (resting(x)) return;
      const { top, bottom } = this.track.walls(x), r = rnd(SUN_MIN, SUN_MAX);
      const open = chance((this.track.width(x) - OPEN_WIDTH) / (GliderTrack.WIDTH_MAX - OPEN_WIDTH) * OPEN_CHANCE);
      const y = open ? rnd(top, bottom) : chance(0.5) ? top - r / 2 : bottom + r / 2;
      // Their orbits cross the track; a second one is well outside the first.
      const planets = [], count = x < PLANETS_FROM ? 0 : chance(0.5) ? 1 : 2;
      let orbit = Math.max(Math.abs(y - this.track.mid(x)) + rnd(80, 220), r + PLANET_MAX + 40);
      for (let i = 0; i < count; i++) {
        planets.push({ angle: rnd(0, 2 * Math.PI), speed: rnd(0.3, 0.55) * (chance(0.5) ? 1 : -1), orbit,
          r: rnd(PLANET_MIN, PLANET_MAX), flash: 0, hitsLeft: PLANET_HITS });
        orbit += rnd(150, 260);
      }
      this.suns[slot] = { x, y, r, planets };
    }
    tryIce(x, r) {
      const y = this.across(x, r * 0.4);
      if (!this.isClear(x, y, r)) return false;
      this.ice = { x, y, r };
      return true;
    }
    tryPad(x) {
      const y = this.across(x, BOOST_HALF_WIDTH + 30), lane = y - this.track.mid(x);
      for (const side of [-1, 0, 1]) {                // the start, middle and end of it
        const px = x + side * BOOST_HALF_LENGTH * 0.6;
        if (!this.isClear(px, this.track.mid(px) + lane, BOOST_HALF_WIDTH)) return false;
      }
      this.pad = { x, y };
      return true;
    }
    tryPowerUp(x) {
      const y = this.across(x, 100), roll = Math.random();
      if (!this.isClear(x, y, POWER_UP_R)) return false;
      this.powerUp = { x, y, kind: roll < 0.3 ? "shield" : roll < 0.6 ? "rapid" : roll < 0.85 ? "repel" : "life" };
      return true;
    }
    tryCoins(x) {                                     // a line of them along the track
      const lane = this.across(x, 70) - this.track.mid(x), line = [];
      for (let i = 0; i < COINS; i++) {
        const cx = x + i * COIN_GAP, { top, bottom } = this.track.walls(cx);
        const y = constrain(this.track.mid(cx) + lane, top + 60, bottom - 60);
        if (!this.isClear(cx, y, COIN_R)) return false;
        line.push({ x: cx, y });
      }
      this.coinLine = line;
      return true;
    }
    // Tries a few random heights, and goes without if none is free. The one it replaces is behind the screen.
    place(k, x) {
      if (k === "sun") { this.placeSun(x); return; }
      if (k === "ice" && !chance(ICE_CHANCE)) return;
      this[k] = k === "coinLine" ? [] : null;
      const iceR = ICE_MIN + Math.random() ** 2 * (ICE_MAX - ICE_MIN);  // mostly small, a few huge
      for (let i = 0; i < PLACE_TRIES; i++)
        if (k === "ice" ? this.tryIce(x, iceR) : k === "pad" ? this.tryPad(x) : k === "powerUp" ? this.tryPowerUp(x) : this.tryCoins(x))
          return;
    }
    placeRock(x) {
      const { top, bottom } = this.track.walls(x), r = rnd(BIG_MIN, BIG_MAX);
      let y = 0;
      for (let i = 0; i < PLACE_TRIES; i++) {         // if no spot is free, the last one will do
        y = constrain(this.track.mid(x) + rnd(-ROCK_SPREAD, ROCK_SPREAD), top + r, bottom - r);
        if (this.isClear(x, y, r)) break;
      }
      this.addRock(new SpaceRock(x, y, rnd(-30, 10), rnd(-35, 35), r, rnd(-0.6, 0.6)));
    }
    placeAhead() {
      for (const k in PLACING) {
        const p = PLACING[k];
        while (this.nextX[k] < this.x + p.lead) {
          if (this.nextX[k] >= p.from) this.place(k, this.nextX[k]);
          this.cell[k]++;
          this.nextX[k] = (this.cell[k] + rnd(0.2, 0.8)) * p.spacing;
        }
      }
      const want = ROCKS_START + Math.trunc((ROCKS_END - ROCKS_START) * this.progress());
      while (this.rocks.length < want) this.placeRock(this.x + AHEAD + rnd(60, ROCK_SPACING * 2));
    }

    // ---- forces
    visible(x, y) { return x > this.x - BEHIND && x < this.x + AHEAD && Math.abs(y - this.y) < HALF_H; }

    moveBodies() {
      this.bodies = [];
      for (const s of this.suns) {
        if (!s) continue;
        this.bodies.push({ x: s.x, y: s.y, r: s.r, range: s.r * SUN_RANGE, strength: s.r * SUN_PULL, planet: null });
        for (const p of s.planets) {
          p.angle += p.speed * DT;
          p.flash = Math.max(p.flash - DT, 0);
          if (p.hitsLeft)
            this.bodies.push({ x: s.x + Math.cos(p.angle) * p.orbit, y: s.y + Math.sin(p.angle) * p.orbit, r: p.r,
              range: p.r * PLANET_RANGE, strength: p.r * PLANET_PULL, planet: p });
        }
      }
    }
    // A step of the suns' and planets' pull at a place. Strongest up close, nothing at `range`.
    gravity(x, y, scale = 1) {
      let gx = 0, gy = 0;
      for (const b of this.bodies) {
        const dx = b.x - x, dy = b.y - y, d = length(dx, dy);
        if (d === 0 || d >= b.range) continue;
        const pull = b.strength * (1 - d / b.range) ** 2 * scale * DT / d;
        gx += dx * pull;
        gy += dy * pull;
      }
      return { gx, gy };
    }
    move(thing, scale = 1) {                          // by its speed, bent by gravity
      const { gx, gy } = this.gravity(thing.x, thing.y, scale);
      thing.vx += gx;
      thing.vy += gy;
      this.repel(thing, thing.repelR);
      thing.fromX = thing.x;
      thing.fromY = thing.y;
      thing.x += thing.vx * DT;
      thing.y += thing.vy * DT;
    }
    // Repel is a force field, not a shove: things lose the speed that carries them at the ship, and slide
    // round it. Those without a repelR (the ship's own shots) don't feel it.
    repel(thing, r) {
      if (r === undefined || !this.on("repel")) return;
      const dx = thing.x - this.x, dy = thing.y - this.y, keep = REPEL_R + r;
      if (!within(dx, dy, keep + REPEL_SLOW_ZONE)) return;
      const d = Math.max(length(dx, dy), 1), nx = dx / d, ny = dy / d;
      const rvx = thing.vx - this.vx - this.driftX, rvy = thing.vy - this.vy - this.driftY;
      const inward = -(rvx * nx + rvy * ny);
      if (inward > 0) {
        const stop = inward * (d <= keep ? 1 : Math.min((1 - (d - keep) / REPEL_SLOW_ZONE) * REPEL_BRAKE * DT, 1));
        const sideways = rvy * nx - rvx * ny;
        const slide = stop * REPEL_SLIDE * ((Math.abs(sideways) > 1 ? sideways > 0 : dy >= 0) ? 1 : -1);
        thing.vx += nx * stop - ny * slide;
        thing.vy += ny * stop + nx * slide;
      }
      if (d < keep) { thing.x = this.x + nx * keep; thing.y = this.y + ny * keep; }
    }

    // ---- ship
    // Something has hit the ship: is it still there? The shield stops rocks and bullets; an extra life is
    // used up and gives a moment in which nothing can hurt it.
    survives(shieldHelps) {
      if (this.on("saved") || (shieldHelps && this.on("shield"))) return true;
      if (!this.extraLife) return false;
      this.extraLife = false;
      this.start("saved");
      this.happened("Saved");
      return true;
    }

    fly(steer) {
      this.angle = approach(this.angle, steer * MAX_ANGLE, (steer ? TURN : LEVEL_OUT) * DT);
      const dirX = Math.cos(this.angle), dirY = Math.sin(this.angle);
      const cruise = CRUISE * (1 + BOOST_SPEED * Math.min(this.left.boost / BOOST_FADE, 1));
      this.vx += dirX * cruise * THRUST * DT;
      this.vy += dirY * cruise * THRUST * DT;

      // Swing its path round to the nose, so that a turn keeps its speed.
      const speed = length(this.vx, this.vy);
      this.vx += (dirX * speed - this.vx) * REDIRECT * DT;
      this.vy += (dirY * speed - this.vy) * REDIRECT * DT;
      const { gx, gy } = this.gravity(this.x, this.y);
      this.driftX += gx;
      this.driftY += gy;

      const kept = DRAG ** DT, drift = DRIFT_KEPT ** DT;
      this.vx = Math.max(this.vx * kept, 0);
      this.vy *= kept;
      const now = length(this.vx, this.vy), most = cruise * OVERSPEED;
      if (now > most) { this.vx *= most / now; this.vy *= most / now; }
      this.driftX *= drift;
      this.driftY *= drift;
      this.x += (this.vx + this.driftX) * DT;
      this.y += (this.vy + this.driftY) * DT;
      this.furthest = Math.max(this.furthest, this.x);
    }

    pickUp() {
      const { x, y, pad, powerUp, ice } = this;
      const inside = pad !== null && Math.abs(x - pad.x) < BOOST_HALF_LENGTH && Math.abs(y - this.padY(x)) < BOOST_HALF_WIDTH;
      if (inside) {
        if (!this.onPad) { this.start("boost"); this.happened("Boost"); }
        const slope = this.track.slope(x), push = (this.onPad ? BOOST_PUSH * DT : BOOST_KICK) / length(1, slope);
        this.vx += push;
        this.vy += push * slope;
        this.left.boost = GLIDER_EFFECTS.boost.s;
      }
      this.onPad = inside;

      if (powerUp && within(powerUp.x - x, powerUp.y - y, POWER_UP_R + SHIP_R)) {
        this.powerUp = null;
        this.start(powerUp.kind);
        if (powerUp.kind === "life") this.extraLife = true;
        if (powerUp.kind === "shield") this.left.freeze = 0;
        this.happened({ shield: "GotShield", rapid: "GotRapid", repel: "GotRepel", life: "GotLife" }[powerUp.kind]);
      }

      for (const c of this.coinLine.filter(c => within(c.x - x, c.y - y, COIN_R + SHIP_R))) {
        this.coinLine.splice(this.coinLine.indexOf(c), 1);
        this.happened("Coin");
        if (!this.coinsNeeded() || ++this.coins < this.coinsNeeded()) continue;
        this.coins = 0;
        this.ammoTier++;
        this.ammo = this.ammoCap();                   // a bigger bar comes filled
        this.start("ammo");
        this.happened("AmmoUp");
      }

      // Ice freezes the gun until a while after leaving it. The shield keeps the cold out.
      if (ice && !this.on("shield") && within(ice.x - x, ice.y - y, ice.r * 0.9)) {
        if (!this.on("freeze")) { this.start("freeze"); this.happened("Freeze"); }
        this.left.freeze = GLIDER_EFFECTS.freeze.s;
      }
    }

    hitScenery() {                                    // the walls, suns and planets; true = the ship is destroyed
      let { top, bottom } = this.track.walls(this.x);
      top += SHIP_WALL_R;
      bottom -= SHIP_WALL_R;
      if (this.y < top || this.y > bottom) {
        const hadLife = this.extraLife;
        if (!this.on("shield") && !this.survives(false)) return true;
        if (hadLife && !this.extraLife) {             // just saved: back to the middle of the track
          this.y = this.track.mid(this.x);
          this.vy = this.driftX = this.driftY = this.angle = 0;
        } else {                                      // held in: it slides along the wall
          const up = this.y < top, keep = up ? Math.max : Math.min;
          this.y = up ? top : bottom;
          this.vy = keep(this.vy, 0);
          this.driftY = keep(this.driftY, 0);
        }
      }
      for (const b of this.bodies)                    // if it survives, it flies through
        if (within(b.x - this.x, b.y - this.y, b.r * BODY_HIT + SHIP_R) && !this.survives(false)) return true;
      return false;
    }

    // ---- shooting
    fire() {                                          // one shot, if the gun is ready
      if (this.cooldown > 0 || this.on("freeze") || (this.ammo <= 0 && !this.on("rapid")) || this.shots.length >= SHOTS) return;
      const dirX = Math.cos(this.angle), dirY = Math.sin(this.angle);
      this.shots.push({ x: this.x + dirX * SHIP_R, y: this.y + dirY * SHIP_R,
        vx: this.vx + dirX * SHOT_SPEED, vy: this.vy + dirY * SHOT_SPEED, life: SHOT_LIFE });
      this.cooldown = this.on("rapid") ? RAPID_COOLDOWN : COOLDOWN;
      this.happened(this.on("rapid") ? "RapidShot" : "Shot");
    }

    shotHits(s) {                                     // did it hit something on its way here?
      const hits = (x, y, r) => passes(s.fromX, s.fromY, s.x, s.y, x, y, r + SHOT_R);
      const body = this.bodies.find(b => !(b.planet && !b.planet.hitsLeft) && hits(b.x, b.y, b.r * BODY_HIT));
      if (body) {
        if (body.planet && --body.planet.hitsLeft === 0) {
          this.award(body.x, body.y, Math.trunc(body.r * PLANET_POINTS));
          this.debris.burst(body.x, body.y, body.r * 1.4, 24, body.r * 8, 0);
          this.happened("Blast");
          return true;
        }
        if (body.planet) { body.planet.flash = 0.15; this.happened("Pop"); }   // suns don't care
        this.debris.sparks(s.x, s.y, 3, 220, 0.6);
        return true;
      }
      if (this.raider) {
        const x = this.x + this.raider.ox, y = this.y + this.raider.oy;
        if (hits(x, y, RAIDER_R)) {
          this.raider = null;
          this.award(x, y, RAIDER_POINTS);
          this.debris.burst(x, y, RAIDER_R * 2, 24, 480, 0.95);
          this.happened("Blast");
          return true;
        }
      }
      const rock = this.rocks.find(r => hits(r.x, r.y, r.r * ROCK_HIT));
      if (!rock) return false;
      this.award(rock.x, rock.y, ROCK_POINTS);
      this.breakRock(rock, s.vx, s.vy);
      return true;
    }

    moveShots(firing) {
      this.cooldown = Math.max(this.cooldown - DT, 0);
      if (!firing) this.ammo = Math.min(this.ammo + AMMO_REGEN * this.ammoCap() * DT, this.ammoCap());
      else {
        this.fire();
        if (!this.on("rapid") && !this.on("freeze")) this.ammo = Math.max(this.ammo - AMMO_DRAIN * DT, 0);
      }
      for (const s of this.shots) {
        this.move(s);
        s.life -= DT;
        if (this.shotHits(s)) s.life = 0;
      }
      this.shots = this.shots.filter(s => s.life > 0);
    }

    // ---- rocks and raiders
    moveRocks() {                                     // true = one has destroyed the ship
      for (const r of [...this.rocks]) {
        r.repelR = r.r;
        this.move(r, ROCK_PULL);
        r.angle += r.spin * DT;
        const { top, bottom } = this.track.walls(r.x);
        if (r.y < top + r.r) { r.y = top + r.r; r.vy = Math.max(r.vy, 0); }   // slides along the walls
        else if (r.y > bottom - r.r) { r.y = bottom - r.r; r.vy = Math.min(r.vy, 0); }

        const swallowed = this.bodies.some(b => within(b.x - r.x, b.y - r.y, b.r * BODY_HIT + r.r * 0.3));
        if (r.x < this.x - BEHIND - r.r || (swallowed && !this.visible(r.x, r.y)))
          this.rocks.splice(this.rocks.indexOf(r), 1);                  // placeAhead() makes a new one
        else if (swallowed) this.breakRock(r, 0, 0);
        else if (within(r.x - this.x, r.y - this.y, r.r * ROCK_HIT + SHIP_R)) {
          if (!this.survives(true)) return true;
          this.award(r.x, r.y, ROCK_POINTS);
          this.breakRock(r, 0, 0);
        }
      }
      return false;
    }

    // One at a time: it flies in from the right, then keeps pace with the ship on an oval, shooting until shot down.
    moveRaider() {
      if (this.furthest >= RAIDERS_FROM && !resting(this.x + AHEAD)) {
        this.raiderIn -= DT;
        if (this.raiderIn <= 0) {
          this.raiderIn = rnd(12, 20) * (1 - 0.4 * this.progress());
          if (!this.raider) {
            const orbit = rnd(-1, 1);
            this.raider = { seen: false, attacking: false, ox: AHEAD + RAIDER_LEAD, oy: Math.sin(orbit) * ORBIT_RY, orbit,
              orbitSpeed: rnd(0.5, 0.9) * (chance(0.5) ? 1 : -1), fireIn: rnd(0.7, 1.2), heading: Math.PI, wobble: rnd(0, 2 * Math.PI) };
            this.happened("Warning");
          }
        }
      }
      const r = this.raider;
      if (!r) return;

      // Where it wants to be: its place on the oval, weaving a little so that it never looks parked.
      const toX = ORBIT_X + Math.cos(r.orbit) * ORBIT_RX + Math.sin(this.time * 1.3 + r.wobble) * RAIDER_WEAVE - r.ox;
      const toY = Math.sin(r.orbit) * ORBIT_RY + Math.cos(this.time * 1.9 + r.wobble * 1.7) * RAIDER_WEAVE - r.oy;
      if (r.attacking) {
        r.orbit += r.orbitSpeed * DT;
        r.ox += toX * 6 * DT;
        r.oy += toY * 6 * DT;
        r.heading = Math.atan2(-r.oy, -r.ox);
      } else {
        const d = length(toX, toY), move = RAIDER_SPEED * DT;
        if (d <= move) r.attacking = true;
        else {
          r.ox += toX / d * move;
          r.oy += toY / d * move;
          r.heading = Math.atan2(toY, toX);
        }
      }

      const inView = this.visible(this.x + r.ox, this.y + r.oy);
      r.seen = r.seen || inView;
      r.fireIn -= DT;
      if (r.fireIn <= 0 && inView) {                  // so that every shot can be seen coming
        r.fireIn = rnd(0.7, 1.2);
        this.raiderFires();
      }
    }
    raiderFires() {                                   // at the ship
      const { ox, oy } = this.raider, d = Math.max(length(ox, oy), 1), dirX = -ox / d, dirY = -oy / d;
      if (this.bullets.length >= BULLETS) return;
      this.bullets.push({ x: this.x + ox + dirX * RAIDER_R, y: this.y + oy + dirY * RAIDER_R,
        vx: this.vx + dirX * BULLET_SPEED, vy: this.vy + dirY * BULLET_SPEED, life: BULLET_LIFE, repelR: BULLET_R });
      this.happened("EnemyShot");
    }

    moveBullets() {                                   // the raider's; true = one has destroyed the ship
      const shipFromX = this.x - (this.vx + this.driftX) * DT, shipFromY = this.y - (this.vy + this.driftY) * DT;
      for (const b of this.bullets) {
        this.move(b);
        b.life -= DT;
        // A shot and a bullet that meet destroy each other.
        const shot = this.shots.find(s => s.life > 0 && meet(s, b, SHOT_R * 2));
        let popped = !!shot;
        if (shot) shot.life = 0;
        // Both the bullet and the ship move, so look at its way as seen from the ship.
        if (!popped && b.life > 0 && passes(b.fromX - shipFromX, b.fromY - shipFromY, b.x - this.x, b.y - this.y,
          0, 0, SHIP_R + BULLET_R)) {
          if (!this.survives(true)) return true;
          popped = true;
        }
        if (popped) {
          b.life = 0;
          this.debris.burst(b.x, b.y, 20, 7, 220, 0.9);
          this.happened("Pop");
        }
      }
      this.bullets = this.bullets.filter(b => b.life > 0);
      this.shots = this.shots.filter(s => s.life > 0);
      return false;
    }

    // steer: -1 up, 1 down, 0 level out. false = the ship is destroyed.
    step(steer, firing) {
      this.time += DT;
      const frozen = this.on("freeze");
      for (const e in this.left) this.left[e] = Math.max(this.left[e] - DT, 0);
      if (frozen && !this.on("freeze")) this.happened("Thaw");
      if (!this.on("boost")) this.comboLeft = Math.max(this.comboLeft - DT, 0);   // a boost keeps the combo going
      if (this.comboLeft <= 0) this.combo = 0;

      this.moveBodies();
      this.fly(steer);
      this.placeAhead();
      this.pickUp();
      let destroyed = this.hitScenery();
      if (!destroyed) { this.moveShots(firing); destroyed = this.moveRocks(); }
      if (!destroyed) { this.moveRaider(); destroyed = this.moveBullets(); }
      this.debris.step(DT, this.vx, this.vy);
      if (destroyed) {
        this.debris.burst(this.x, this.y, SHIP_R * 4, SpaceDebris.CHIPS, 500, 0);
        this.happened("Destroyed");
      }
      return !destroyed;
    }
  };
})();
