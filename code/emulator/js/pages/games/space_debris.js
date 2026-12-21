// What flies off things that are hit in Glider and Box Blaster: chips, rings, and the points earned. Only for show
// (ui/pages/games/space_debris). There is room for a fixed number of each; the oldest make way.
class SpaceDebris {
  static CHIPS = 48;
  static RINGS = 4;
  static LABELS = 3;
  static RING_S = 0.4;                // how long they last
  static LABEL_S = 1;
  static CHIP_S = 0.8;                // the longest a chip lasts
  static CHIP_SLOW = 1.9;             // how quickly chips lose their speed, per second
  static LABEL_CARRY = 0.9;
  static LABEL_RISE = 110;            // per second
  chips = [];                         // carry: how much of the ship's speed it shares
  rings = [];
  labels = [];

  static add(list, item, most) {
    list.push(item);
    if (list.length > most) list.shift();
  }

  step(dt, shipVx, shipVy) {
    const D = SpaceDebris, keep = 1 - D.CHIP_SLOW * dt;
    for (const c of this.chips) {
      c.x += (c.vx + c.carry * shipVx) * dt;
      c.y += (c.vy + c.carry * shipVy) * dt;
      c.vx *= keep;
      c.vy *= keep;
      c.life -= dt;
    }
    for (const r of this.rings) {
      r.age += dt;
      r.x += r.carry * shipVx * dt;
      r.y += r.carry * shipVy * dt;
    }
    for (const l of this.labels) {
      l.age += dt;
      l.x += D.LABEL_CARRY * shipVx * dt;
      l.y += (D.LABEL_CARRY * shipVy - D.LABEL_RISE) * dt;
    }
    this.chips = this.chips.filter(c => c.life > 0);
    this.rings = this.rings.filter(r => r.age < D.RING_S);
    this.labels = this.labels.filter(l => l.age < D.LABEL_S);
  }

  sparks(x, y, count, speed, carry) {                 // chips only
    const D = SpaceDebris;
    for (let i = 0; i < count; i++) {
      const angle = space.rnd(0, 2 * Math.PI), v = space.rnd(0.2, 1) * speed;
      D.add(this.chips, { x, y, vx: Math.cos(angle) * v, vy: Math.sin(angle) * v, carry, life: space.rnd(0.3, 1) * D.CHIP_S }, D.CHIPS);
    }
  }
  // `count` chips and a ring from something `radius` in size. With carry near 1 it stays in view as the
  // ship flies on.
  burst(x, y, radius, count, speed, carry) {
    this.sparks(x, y, count, speed, carry);
    SpaceDebris.add(this.rings, { x, y, carry, size: radius, age: 0 }, SpaceDebris.RINGS);
  }
  label(x, y, points) { SpaceDebris.add(this.labels, { x, y, age: 0, points }, SpaceDebris.LABELS); }
}
