#include "ui/pages/games/glider_game.h"
#include <Arduino.h>

using namespace space;

static constexpr float DT = STEP_S;

// ---- Ship
static constexpr float CRUISE      = 950;    // the speed it settles at
static constexpr float DRAG        = 0.58f;  // speed kept after a second
static constexpr float THRUST      = 0.545f; // per unit of cruise speed: -ln(DRAG)
static constexpr float OVERSPEED   = 1.15f;  // the most that gravity can push it to
static constexpr float REDIRECT    = 9;      // how hard the nose bends its path, per second
static constexpr float MAX_ANGLE   = 1;      // furthest the nose turns
static constexpr float TURN        = 4.5f;   // per second, while steering...
static constexpr float LEVEL_OUT   = 6;      // ...and back
static constexpr float SHIP_R      = 26;     // for hitting things
static constexpr float SHIP_WALL_R = 32;     // for hitting the walls
static constexpr float DRIFT_KEPT  = 0.35f;  // of gravity's push, after a second

// ---- Gun
static constexpr float SHOT_SPEED = 2000, SHOT_LIFE = 0.76f, SHOT_R = 10;
static constexpr float COOLDOWN = 0.1f, RAPID_COOLDOWN = 0.07f;
static constexpr float AMMO_DRAIN = 0.5f, AMMO_REGEN = 0.3f;   // per second
static constexpr int COMBO_STEP = 2, COMBO_MAX = 5;            // kills per extra multiplier

// ---- How it gets harder, in distance flown
static constexpr float FULL_DIFFICULTY = 90000;
static constexpr float RAIDERS_FROM = 13000, SUNS_FROM = 18000, PLANETS_FROM = 32000;
// The last stretch of every period is calm: no suns, planets or new raiders.
static constexpr float REST_FROM = 22000, REST_PERIOD = 16000, REST_LENGTH = 3000;

// ---- Rocks
static constexpr int ROCKS_START = 2, ROCKS_END = 5;
static constexpr float ROCK_SPACING = 750, ROCK_SPREAD = 160;
static constexpr float ROCK_PULL = 0.15f;    // they crawl: with all of it, every one would end up in a sun
static constexpr int ROCK_POINTS = 100;

// ---- Suns and planets
static constexpr float SUN_MIN = 70, SUN_MAX = 150, SUN_PULL = 20, SUN_RANGE = 4.5f;   // pull: per unit of radius
static constexpr float PLANET_MIN = 40, PLANET_MAX = 70, PLANET_PULL = 80, PLANET_RANGE = 7;
static constexpr float BODY_HIT = 0.9f;
static constexpr int PLANET_HITS = 5, PLANET_POINTS = 4;                               // points: per unit of radius

// ---- Pickups
static constexpr float COIN_R = 28, COIN_GAP = 110, POWER_UP_R = 60;
static constexpr float ICE_MIN = 60, ICE_MAX = 230, ICE_CHANCE = 0.7f;
static constexpr float BOOST_HALF_WIDTH = 70, BOOST_KICK = 550, BOOST_PUSH = 3000, BOOST_SPEED = 0.4f, BOOST_FADE = 0.6f;
static constexpr int COINS_NEEDED[GliderGame::AMMO_TIERS] = {8, 12, 16, 20, 24};

// ---- Raider
static constexpr float RAIDER_R = 30, RAIDER_LEAD = 250, RAIDER_SPEED = 600, RAIDER_WEAVE = 40;
static constexpr float ORBIT_X = 800, ORBIT_RX = 110, ORBIT_RY = 180;                  // the oval it circles, from the ship
static constexpr float BULLET_SPEED = 900, BULLET_LIFE = 2.2f, BULLET_R = 8;
static constexpr int RAIDER_POINTS = 300;

// ---- Repel
static constexpr float REPEL_SLOW_ZONE = 120, REPEL_BRAKE = 25, REPEL_SLIDE = 0.45f;

// Seconds each effect lasts, in the order of Effect. Life and Ammo are only announced; Saved is the time
// nothing can hurt the ship after an extra life has been used.
static constexpr float EFFECT_S[] = {7, 4, 5, 1.6f, 1.6f, 1.6f, 2.5f, 2};
static_assert(sizeof(EFFECT_S) / sizeof(EFFECT_S[0]) == (int)Effect::Count, "one per effect");

// What is placed along the track, in the order of Kind: one per `spacing` on average, none before `from`,
// `lead` ahead of the ship. Suns go first, as they can't move out of the way of anything else.
struct Placing { float spacing, from, lead; };
static constexpr float LEAD = GliderGame::AHEAD + 300;
static constexpr Placing PLACING[] = {
  {2400, SUNS_FROM, GliderGame::AHEAD + 1200}, {8000, 5000, LEAD}, {6000, 900, LEAD}, {15000, 6000, LEAD}, {9000, 3000, LEAD},
};
// Two of a kind are at least 0.4 of the spacing apart (see placeAhead).
static_assert(6000 * 0.4f > LEAD + GliderGame::BEHIND + GliderGame::BOOST_HALF_LENGTH, "a boost pad would vanish while in view");

static constexpr int PLACE_TRIES = 8;
static constexpr float PLACE_GAP = 24;

// ============================ Helpers ============================

static bool within(float dx, float dy, float r) { return dx * dx + dy * dy < r * r; }
static float approach(float v, float to, float by) { return v < to ? min(v + by, to) : max(v - by, to); }

static bool resting(float x)
{
  return x >= REST_FROM && fmodf(x - REST_FROM, REST_PERIOD) > REST_PERIOD - REST_LENGTH;
}

// ============================ State ============================

void GliderGame::reset()
{
  track.seed = random(0x7FFFFFFF);
  debris.reset();
  x = 0;
  y = track.mid(0);
  vx = vy = driftX = driftY = angle = 0;
  time = furthest = 0;
  bonus = combo = coins = ammoTier = 0;
  comboLeft = cooldown = 0;
  ammo = 1;
  extraLife = onPad = false;
  for (int i = 0; i < (int)Effect::Count; i++)
    left[i] = startedAt[i] = 0;

  bodyCount = 0;
  for (GliderSun &s : suns)       s.on = false;
  for (SpaceRock &r : rocks)     r.on = false;
  for (SpaceBullet &s : shots)   s.life = 0;
  for (SpaceBullet &b : bullets) b.life = 0;
  raider.on = false;
  raiderIn = 4;
  ice.on = pad.on = powerUp.on = false;
  coinLine.on = 0;
  for (int k = 0; k < KINDS; k++)
  {
    cell[k] = 0;
    nextX[k] = 0;
  }
  placeAhead();
  event = SpaceEvent::None;
}

float GliderGame::fraction(Effect e) const { return left[(int)e] / EFFECT_S[(int)e]; }
int GliderGame::multiplier() const { return min(1 + combo / COMBO_STEP, (int)COMBO_MAX); }
int GliderGame::coinsNeeded() const { return ammoTier < AMMO_TIERS ? COINS_NEEDED[ammoTier] : 0; }
float GliderGame::progress() const { return min(furthest / FULL_DIFFICULTY, 1.0f); }

float GliderGame::intensity() const
{
  return min(0.55f + 0.25f * progress() + (raider.on ? 0.12f : 0) + (on(Effect::Boost) ? 0.08f : 0), 1.0f);
}

void GliderGame::start(Effect e)
{
  left[(int)e] = EFFECT_S[(int)e];
  startedAt[(int)e] = time;
}

Effect GliderGame::latestEffect() const
{
  int latest = (int)Effect::None;
  for (int i = 0; i < (int)Effect::Count; i++)
    if (left[i] > 0 && (latest == (int)Effect::None || startedAt[i] >= startedAt[latest]))
      latest = i;
  return (Effect)latest;
}

void GliderGame::award(float atX, float atY, int points)
{
  points *= multiplier();
  bonus += points;
  combo++;
  comboLeft = COMBO_S;
  debris.label(atX, atY, points);
}

// ============================ Placing things ahead ============================

// Is a circle there clear of everything placed so far?
bool GliderGame::isClear(float atX, float atY, float r) const
{
  r += PLACE_GAP;
  for (const GliderSun &s : suns)
    if (s.on && within(s.x - atX, s.y - atY, s.r + r))
      return false;
  if (ice.on && within(ice.x - atX, ice.y - atY, ice.r + r))
    return false;
  if (pad.on && fabsf(pad.x - atX) < BOOST_HALF_LENGTH + r && fabsf(padY(atX) - atY) < BOOST_HALF_WIDTH + r)
    return false;
  if (powerUp.on && within(powerUp.x - atX, powerUp.y - atY, POWER_UP_R + r))
    return false;
  for (int i = 0; i < COINS; i++)
    if ((coinLine.on & (1 << i)) && within(coinLine.x[i] - atX, coinLine.y[i] - atY, COIN_R + r))
      return false;
  return true;
}

// A random height at atX, at least `margin` from the walls.
float GliderGame::across(float atX, float margin) const
{
  float top, bottom;
  track.walls(atX, top, bottom);
  return rnd(top + margin, max(bottom - margin, top + margin));
}

// On a wall, half sunk in it, so you see what its planets circle; on a wide stretch maybe out in the open.
void GliderGame::placeSun(float atX)
{
  static constexpr float OPEN_WIDTH = 1.7f, OPEN_CHANCE = 0.75f;
  GliderSun &s = suns[cell[SUN] % SUNS];          // the oldest is far behind by now
  s.on = !resting(atX);
  if (!s.on)
    return;
  float top, bottom;
  track.walls(atX, top, bottom);
  s.x = atX;
  s.r = rnd(SUN_MIN, SUN_MAX);
  if (chance((track.width(atX) - OPEN_WIDTH) / (GliderTrack::WIDTH_MAX - OPEN_WIDTH) * OPEN_CHANCE))
    s.y = rnd(top, bottom);
  else
    s.y = chance(0.5f) ? top - s.r / 2 : bottom + s.r / 2;

  // Their orbits cross the track; a second one is well outside the first.
  s.planets = atX < PLANETS_FROM ? 0 : random(1, 3);
  float orbit = max(fabsf(s.y - track.mid(atX)) + rnd(80, 220), s.r + PLANET_MAX + 40);
  for (int i = 0; i < s.planets; i++)
  {
    s.planet[i] = {rnd(0, TWO_PI), rnd(0.3f, 0.55f) * (chance(0.5f) ? 1 : -1), orbit,
                   rnd(PLANET_MIN, PLANET_MAX), 0, PLANET_HITS};
    orbit += rnd(150, 260);
  }
}

bool GliderGame::tryIce(float atX, float r)
{
  const float atY = across(atX, r * 0.4f);
  if (!isClear(atX, atY, r))
    return false;
  ice = {true, atX, atY, r};
  return true;
}

bool GliderGame::tryPad(float atX)
{
  const float atY = across(atX, BOOST_HALF_WIDTH + 30), lane = atY - track.mid(atX);
  for (int side = -1; side <= 1; side++)          // the start, middle and end of it
  {
    const float px = atX + side * BOOST_HALF_LENGTH * 0.6f;
    if (!isClear(px, track.mid(px) + lane, BOOST_HALF_WIDTH))
      return false;
  }
  pad = {true, atX, atY};
  return true;
}

bool GliderGame::tryPowerUp(float atX)
{
  const float atY = across(atX, 100);
  if (!isClear(atX, atY, POWER_UP_R))
    return false;
  const int roll = random(100);
  powerUp = {true, atX, atY, roll < 30 ? Effect::Shield : roll < 60 ? Effect::Rapid : roll < 85 ? Effect::Repel : Effect::Life};
  return true;
}

bool GliderGame::tryCoins(float atX)              // a line of them along the track
{
  const float lane = across(atX, 70) - track.mid(atX);
  for (int i = 0; i < COINS; i++)
  {
    float top, bottom;
    const float cx = atX + i * COIN_GAP;
    track.walls(cx, top, bottom);
    coinLine.x[i] = cx;
    coinLine.y[i] = limit(track.mid(cx) + lane, top + 60, bottom - 60);
    if (!isClear(cx, coinLine.y[i], COIN_R))
      return false;
  }
  coinLine.on = (1 << COINS) - 1;
  return true;
}

// Tries a few random heights, and goes without if none is free. The one it replaces is behind the screen.
void GliderGame::place(Kind k, float atX)
{
  if (k == SUN)
  {
    placeSun(atX);
    return;
  }
  if (k == ICE && !chance(ICE_CHANCE))
    return;
  if (k == ICE)       ice.on = false;
  if (k == PAD)       pad.on = false;
  if (k == POWER_UP)  powerUp.on = false;
  if (k == COIN_LINE) coinLine.on = 0;
  const float u = rnd(0, 1), iceR = ICE_MIN + u * u * (ICE_MAX - ICE_MIN);   // mostly small, a few huge
  for (int i = 0; i < PLACE_TRIES; i++)
    if (k == ICE ? tryIce(atX, iceR) : k == PAD ? tryPad(atX) : k == POWER_UP ? tryPowerUp(atX) : tryCoins(atX))
      return;
}

void GliderGame::placeRock(float atX)
{
  SpaceRock *rock = freePlace(rocks);
  if (!rock)
    return;
  float top, bottom, atY = 0;
  track.walls(atX, top, bottom);
  const float r = rnd(SpaceRock::BIG_MIN, SpaceRock::BIG_MAX);
  for (int i = 0; i < PLACE_TRIES; i++)           // if no spot is free, the last one will do
  {
    atY = limit(track.mid(atX) + rnd(-ROCK_SPREAD, ROCK_SPREAD), top + r, bottom - r);
    if (isClear(atX, atY, r))
      break;
  }
  *rock = SpaceRock::make(atX, atY, rnd(-30, 10), rnd(-35, 35), r, rnd(-0.6f, 0.6f));
}

void GliderGame::placeAhead()
{
  for (int k = 0; k < KINDS; k++)
  {
    const Placing &p = PLACING[k];
    while (nextX[k] < x + p.lead)
    {
      if (nextX[k] >= p.from)
        place((Kind)k, nextX[k]);
      cell[k]++;
      nextX[k] = (cell[k] + rnd(0.2f, 0.8f)) * p.spacing;
    }
  }
  int count = 0;
  for (const SpaceRock &r : rocks)
    count += r.on;
  for (const int want = ROCKS_START + (int)((ROCKS_END - ROCKS_START) * progress()); count < want; count++)
    placeRock(x + AHEAD + rnd(60, ROCK_SPACING * 2));
}

// ============================ Forces ============================

bool GliderGame::visible(float atX, float atY) const
{
  return atX > x - BEHIND && atX < x + AHEAD && fabsf(atY - y) < HALF_H;
}

void GliderGame::moveBodies()
{
  bodyCount = 0;
  for (GliderSun &s : suns)
  {
    if (!s.on)
      continue;
    bodies[bodyCount++] = {s.x, s.y, s.r, s.r * SUN_RANGE, s.r * SUN_PULL, nullptr};
    for (int i = 0; i < s.planets; i++)
    {
      GliderPlanet &p = s.planet[i];
      p.angle += p.speed * DT;
      p.flash = max(p.flash - DT, 0.0f);
      if (p.hitsLeft)
        bodies[bodyCount++] = {s.x + cosf(p.angle) * p.orbit, s.y + sinf(p.angle) * p.orbit, p.r,
                               p.r * PLANET_RANGE, p.r * PLANET_PULL, &p};
    }
  }
}

// Adds a step of the suns' and planets' pull at a place to a speed. Strongest up close, nothing at `range`.
void GliderGame::gravity(float atX, float atY, float &toVx, float &toVy, float scale) const
{
  for (int i = 0; i < bodyCount; i++)
  {
    const GliderBody &b = bodies[i];
    const float dx = b.x - atX, dy = b.y - atY;
    if (fabsf(dx) >= b.range || fabsf(dy) >= b.range)
      continue;
    const float d = length(dx, dy);
    if (d == 0 || d >= b.range)
      continue;
    const float closeness = 1 - d / b.range, pull = b.strength * closeness * closeness * scale * DT / d;
    toVx += dx * pull;
    toVy += dy * pull;
  }
}

// Repel is a force field, not a shove: things lose the speed that carries them at the ship, and slide round it.
template <typename T>
void GliderGame::repel(T &thing, float r) const
{
  if (!on(Effect::Repel))
    return;
  const float dx = thing.x - x, dy = thing.y - y, keep = REPEL_R + r;
  if (!within(dx, dy, keep + REPEL_SLOW_ZONE))
    return;
  const float d = max(length(dx, dy), 1.0f), nx = dx / d, ny = dy / d;
  const float rvx = thing.vx - vx - driftX, rvy = thing.vy - vy - driftY;
  const float inward = -(rvx * nx + rvy * ny);
  if (inward > 0)
  {
    const float stop = inward * (d <= keep ? 1.0f : min((1 - (d - keep) / REPEL_SLOW_ZONE) * REPEL_BRAKE * DT, 1.0f));
    const float sideways = rvy * nx - rvx * ny;
    const float slide = stop * REPEL_SLIDE * ((fabsf(sideways) > 1 ? sideways > 0 : dy >= 0) ? 1 : -1);
    thing.vx += nx * stop - ny * slide;
    thing.vy += ny * stop + nx * slide;
  }
  if (d < keep)
  {
    thing.x = x + nx * keep;
    thing.y = y + ny * keep;
  }
}

// ============================ Ship ============================

// Something has hit the ship: is it still there? The shield stops rocks and bullets; an extra life is used up
// and gives a moment in which nothing can hurt it.
bool GliderGame::survives(bool shieldHelps)
{
  if (on(Effect::Saved) || (shieldHelps && on(Effect::Shield)))
    return true;
  if (!extraLife)
    return false;
  extraLife = false;
  start(Effect::Saved);
  happened(SpaceEvent::Saved);
  return true;
}

void GliderGame::fly(int steer)
{
  static const float KEPT = powf(DRAG, DT), DRIFT = powf(DRIFT_KEPT, DT);

  angle = approach(angle, steer * MAX_ANGLE, (steer ? TURN : LEVEL_OUT) * DT);
  const float dirX = cosf(angle), dirY = sinf(angle);
  const float cruise = CRUISE * (1 + BOOST_SPEED * min(left[(int)Effect::Boost] / BOOST_FADE, 1.0f));
  vx += dirX * cruise * THRUST * DT;
  vy += dirY * cruise * THRUST * DT;

  // Swing its path round to the nose, so that a turn keeps its speed.
  const float speed = length(vx, vy);
  vx += (dirX * speed - vx) * REDIRECT * DT;
  vy += (dirY * speed - vy) * REDIRECT * DT;
  gravity(x, y, driftX, driftY);

  vx = max(vx * KEPT, 0.0f);
  vy *= KEPT;
  const float now = length(vx, vy), most = cruise * OVERSPEED;
  if (now > most)
  {
    vx *= most / now;
    vy *= most / now;
  }
  driftX *= DRIFT;
  driftY *= DRIFT;
  x += (vx + driftX) * DT;
  y += (vy + driftY) * DT;
  furthest = max(furthest, x);
}

void GliderGame::pickUp()
{
  const bool inside = pad.on && fabsf(x - pad.x) < BOOST_HALF_LENGTH && fabsf(y - padY(x)) < BOOST_HALF_WIDTH;
  if (inside)
  {
    if (!onPad)
    {
      start(Effect::Boost);
      happened(SpaceEvent::Boost);
    }
    const float slope = track.slope(x), push = (onPad ? BOOST_PUSH * DT : BOOST_KICK) / length(1, slope);
    vx += push;
    vy += push * slope;
    left[(int)Effect::Boost] = EFFECT_S[(int)Effect::Boost];
  }
  onPad = inside;

  if (powerUp.on && within(powerUp.x - x, powerUp.y - y, POWER_UP_R + SHIP_R))
  {
    powerUp.on = false;
    start(powerUp.kind);
    if (powerUp.kind == Effect::Life)
      extraLife = true;
    if (powerUp.kind == Effect::Shield)
      left[(int)Effect::Freeze] = 0;
    happened((SpaceEvent)((int)SpaceEvent::GotShield + (int)powerUp.kind));   // in the same order
  }

  for (int i = 0; i < COINS; i++)
  {
    if (!(coinLine.on & (1 << i)) || !within(coinLine.x[i] - x, coinLine.y[i] - y, COIN_R + SHIP_R))
      continue;
    coinLine.on &= ~(1 << i);
    happened(SpaceEvent::Coin);
    if (!coinsNeeded() || ++coins < coinsNeeded())
      continue;
    coins = 0;
    ammoTier++;
    ammo = ammoCap();                             // a bigger bar comes filled
    start(Effect::Ammo);
    happened(SpaceEvent::AmmoUp);
  }

  // Ice freezes the gun until a while after leaving it. The shield keeps the cold out.
  if (ice.on && !on(Effect::Shield) && within(ice.x - x, ice.y - y, ice.r * 0.9f))
  {
    if (!on(Effect::Freeze))
    {
      start(Effect::Freeze);
      happened(SpaceEvent::Freeze);
    }
    left[(int)Effect::Freeze] = EFFECT_S[(int)Effect::Freeze];
  }
}

// The walls, suns and planets. true = the ship is destroyed.
bool GliderGame::hitScenery()
{
  float top, bottom;
  track.walls(x, top, bottom);
  top += SHIP_WALL_R;
  bottom -= SHIP_WALL_R;
  if (y < top || y > bottom)
  {
    const bool hadLife = extraLife;
    if (!on(Effect::Shield) && !survives(false))
      return true;
    if (hadLife && !extraLife)                    // just saved: back to the middle of the track
    {
      y = track.mid(x);
      vy = driftX = driftY = angle = 0;
    }
    else if (y < top)                             // held in: it slides along the wall
    {
      y = top;
      vy = max(vy, 0.0f);
      driftY = max(driftY, 0.0f);
    }
    else
    {
      y = bottom;
      vy = min(vy, 0.0f);
      driftY = min(driftY, 0.0f);
    }
  }
  for (int i = 0; i < bodyCount; i++)
    if (within(bodies[i].x - x, bodies[i].y - y, bodies[i].r * BODY_HIT + SHIP_R) && !survives(false))
      return true;                                // if it survives, it flies through
  return false;
}

// ============================ Shooting ============================

void GliderGame::fire()
{
  if (cooldown > 0 || on(Effect::Freeze) || (ammo <= 0 && !on(Effect::Rapid)))
    return;
  SpaceBullet *shot = freePlace(shots);
  if (!shot)
    return;
  const float dirX = cosf(angle), dirY = sinf(angle);
  *shot = {x + dirX * SHIP_R, y + dirY * SHIP_R, vx + dirX * SHOT_SPEED, vy + dirY * SHOT_SPEED, SHOT_LIFE};
  cooldown = on(Effect::Rapid) ? RAPID_COOLDOWN : COOLDOWN;
  happened(on(Effect::Rapid) ? SpaceEvent::RapidShot : SpaceEvent::Shot);
}

// Did a shot hit something on its way here?
bool GliderGame::shotHits(const SpaceBullet &s, float fromX, float fromY)
{
  for (int i = 0; i < bodyCount; i++)
  {
    const GliderBody &b = bodies[i];
    if ((b.planet && !b.planet->hitsLeft) || !passes(fromX, fromY, s.x, s.y, b.x, b.y, b.r * BODY_HIT + SHOT_R))
      continue;
    if (b.planet && --b.planet->hitsLeft == 0)
    {
      award(b.x, b.y, (int)(b.r * PLANET_POINTS));
      debris.burst(b.x, b.y, b.r * 1.4f, 24, b.r * 8, 0);
      happened(SpaceEvent::Blast);
      return true;
    }
    if (b.planet)                                 // suns don't care
    {
      b.planet->flash = 0.15f;
      happened(SpaceEvent::Pop);
    }
    debris.sparks(s.x, s.y, 3, 220, 0.6f);
    return true;
  }

  if (raider.on && passes(fromX, fromY, s.x, s.y, x + raider.ox, y + raider.oy, RAIDER_R + SHOT_R))
  {
    raider.on = false;
    award(x + raider.ox, y + raider.oy, RAIDER_POINTS);
    debris.burst(x + raider.ox, y + raider.oy, RAIDER_R * 2, 24, 480, 0.95f);
    happened(SpaceEvent::Blast);
    return true;
  }

  for (SpaceRock &r : rocks)
    if (r.on && passes(fromX, fromY, s.x, s.y, r.x, r.y, r.r * SpaceRock::HIT + SHOT_R))
    {
      award(r.x, r.y, ROCK_POINTS);
      breakRock(rocks, r, s.vx, s.vy);
      return true;
    }
  return false;
}

void GliderGame::moveShots(bool firing)
{
  cooldown = max(cooldown - DT, 0.0f);
  if (!firing)
    ammo = min(ammo + AMMO_REGEN * ammoCap() * DT, ammoCap());
  else
  {
    fire();
    if (!on(Effect::Rapid) && !on(Effect::Freeze))
      ammo = max(ammo - AMMO_DRAIN * DT, 0.0f);
  }
  for (SpaceBullet &s : shots)
  {
    if (s.life <= 0)
      continue;
    const float fromX = s.x, fromY = s.y;
    gravity(s.x, s.y, s.vx, s.vy);
    s.x += s.vx * DT;
    s.y += s.vy * DT;
    s.life -= DT;
    if (shotHits(s, fromX, fromY))
      s.life = 0;
  }
}

// ============================ Rocks and raiders ============================

// true = one has destroyed the ship.
bool GliderGame::moveRocks()
{
  for (SpaceRock &r : rocks)
  {
    if (!r.on)
      continue;
    gravity(r.x, r.y, r.vx, r.vy, ROCK_PULL);
    repel(r, r.r);
    r.x += r.vx * DT;
    r.y += r.vy * DT;
    r.angle += r.spin * DT;
    if (r.x < x - BEHIND - r.r)
    {
      r.on = false;                               // placeAhead() makes a new one
      continue;
    }

    // Stay between the walls: it slides along them.
    float top, bottom;
    track.walls(r.x, top, bottom);
    if (r.y < top + r.r)
    {
      r.y = top + r.r;
      r.vy = max(r.vy, 0.0f);
    }
    else if (r.y > bottom - r.r)
    {
      r.y = bottom - r.r;
      r.vy = min(r.vy, 0.0f);
    }

    for (int i = 0; i < bodyCount && r.on; i++)   // swallowed by a sun or planet
      if (within(bodies[i].x - r.x, bodies[i].y - r.y, bodies[i].r * BODY_HIT + r.r * 0.3f))
      {
        if (visible(r.x, r.y))
          breakRock(rocks, r, 0, 0);
        r.on = false;
      }

    if (r.on && within(r.x - x, r.y - y, r.r * SpaceRock::HIT + SHIP_R))
    {
      if (!survives(true))
        return true;
      award(r.x, r.y, ROCK_POINTS);
      breakRock(rocks, r, 0, 0);
    }
  }
  return false;
}

// One at a time: it flies in from the right, then keeps pace with the ship on an oval, shooting until shot down.
void GliderGame::moveRaider()
{
  if (furthest >= RAIDERS_FROM && !resting(x + AHEAD))
  {
    raiderIn -= DT;
    if (raiderIn <= 0)
    {
      raiderIn = rnd(12, 20) * (1 - 0.4f * progress());
      if (!raider.on)
      {
        const float orbit = rnd(-1, 1);
        raider = {true, false, false, AHEAD + RAIDER_LEAD, sinf(orbit) * ORBIT_RY, orbit,
                  rnd(0.5f, 0.9f) * (chance(0.5f) ? 1 : -1), rnd(0.7f, 1.2f), (float)PI, rnd(0, TWO_PI)};
        happened(SpaceEvent::Warning);
      }
    }
  }
  if (!raider.on)
    return;

  // Where it wants to be: its place on the oval, weaving a little so that it never looks parked.
  GliderRaider &r = raider;
  const float toX = ORBIT_X + cosf(r.orbit) * ORBIT_RX + sinf(time * 1.3f + r.wobble) * RAIDER_WEAVE - r.ox;
  const float toY = sinf(r.orbit) * ORBIT_RY + cosf(time * 1.9f + r.wobble * 1.7f) * RAIDER_WEAVE - r.oy;
  if (r.attacking)
  {
    r.orbit += r.orbitSpeed * DT;
    r.ox += toX * 6 * DT;
    r.oy += toY * 6 * DT;
    r.heading = atan2f(-r.oy, -r.ox);
  }
  else
  {
    const float d = length(toX, toY), move = RAIDER_SPEED * DT;
    if (d <= move)
      r.attacking = true;
    else
    {
      r.ox += toX / d * move;
      r.oy += toY / d * move;
      r.heading = atan2f(toY, toX);
    }
  }

  const bool inView = visible(x + r.ox, y + r.oy);
  r.seen = r.seen || inView;
  r.fireIn -= DT;
  if (r.fireIn <= 0 && inView)                    // so that every shot can be seen coming
  {
    r.fireIn = rnd(0.7f, 1.2f);
    raiderFires();
  }
}

void GliderGame::raiderFires()                    // at the ship
{
  SpaceBullet *bullet = freePlace(bullets);
  if (!bullet)
    return;
  const float d = max(length(raider.ox, raider.oy), 1.0f), dirX = -raider.ox / d, dirY = -raider.oy / d;
  *bullet = {x + raider.ox + dirX * RAIDER_R, y + raider.oy + dirY * RAIDER_R,
             vx + dirX * BULLET_SPEED, vy + dirY * BULLET_SPEED, BULLET_LIFE};
  happened(SpaceEvent::EnemyShot);
}

// The raider's bullets. true = one has destroyed the ship.
bool GliderGame::moveBullets()
{
  const float shipFromX = x - (vx + driftX) * DT, shipFromY = y - (vy + driftY) * DT;
  for (SpaceBullet &b : bullets)
  {
    if (b.life <= 0)
      continue;
    gravity(b.x, b.y, b.vx, b.vy);
    repel(b, BULLET_R);
    const float fromX = b.x, fromY = b.y;
    b.x += b.vx * DT;
    b.y += b.vy * DT;
    b.life -= DT;

    // A shot and a bullet that meet destroy each other.
    bool popped = false;
    for (SpaceBullet &s : shots)
      if (!popped && !s.gone() && s.meets(b, SHOT_R * 2))
      {
        s.life = 0;
        popped = true;
      }
    // Both the bullet and the ship move, so look at its way as seen from the ship.
    if (!popped && b.life > 0 &&
        passes(fromX - shipFromX, fromY - shipFromY, b.x - x, b.y - y, 0, 0, SHIP_R + BULLET_R))
    {
      if (!survives(true))
        return true;
      popped = true;
    }
    if (popped)
    {
      b.life = 0;
      debris.burst(b.x, b.y, 20, 7, 220, 0.9f);
      happened(SpaceEvent::Pop);
    }
  }
  return false;
}

// ============================ Step ============================

bool GliderGame::step(int steer, bool firing)
{
  time += DT;
  const bool frozen = on(Effect::Freeze);
  for (float &s : left)
    s = max(s - DT, 0.0f);
  if (frozen && !on(Effect::Freeze))
    happened(SpaceEvent::Thaw);
  if (!on(Effect::Boost))                         // a boost keeps the combo going
    comboLeft = max(comboLeft - DT, 0.0f);
  if (comboLeft <= 0)
    combo = 0;

  moveBodies();
  fly(steer);
  placeAhead();
  pickUp();
  bool destroyed = hitScenery();
  if (!destroyed)
  {
    moveShots(firing);
    destroyed = moveRocks();
  }
  if (!destroyed)
  {
    moveRaider();
    destroyed = moveBullets();
  }
  debris.step(DT, vx, vy);
  if (destroyed)
  {
    debris.burst(x, y, SHIP_R * 4, SpaceDebris::CHIPS, 500, 0);
    happened(SpaceEvent::Destroyed);
  }
  return !destroyed;
}
