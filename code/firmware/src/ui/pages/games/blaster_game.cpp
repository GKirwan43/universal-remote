#include "ui/pages/games/blaster_game.h"
#include <Arduino.h>

using namespace space;

static constexpr float DT = STEP_S;
static constexpr float W = BlasterGame::W, H = BlasterGame::H;

// ---- Ship
static constexpr float SPEED = 800, GRIP = 8;       // GRIP: how quickly it gets there, and stops, per second
static constexpr float SHIP_R = 30, EDGE = 60;      // EDGE: how near it gets to the sides
static constexpr float TURN = 12;                   // per second
static constexpr float SAFE_S = 1.6f;

// ---- Gun
static constexpr float SHOT_SPEED = 2200, SHOT_LIFE = 1, SHOT_R = 10, COOLDOWN = 0.2f;
static constexpr float AIM_CONE = 0.64f;            // cos of 50 degrees: four directions cover all around
static constexpr int COMBO_STEP = 3, COMBO_MAX = 5; // boxes per extra multiplier

// ---- Boxes: big ones take two hits
static constexpr float BOX_MIN = 42, BOX_MAX = 84, BOX_BIG = 65;
static constexpr float BOX_SPEED = 45, BOX_FADE = 0.4f, BOX_DELAY = 0.4f, BOX_SMALLEST = 0.25f;
static constexpr int BOX_POINTS = 10, BIG_BOX_POINTS = 20, HIT_POINTS = 5;

// ---- What it's up against comes faster as the round goes on: by this much at the end
static constexpr float PACE_END = 1.6f;

// ---- Rocks: one destroys the ship outright
static constexpr int ROCKS_AT_ONCE = 6;

// ---- Enemies
static constexpr float ENEMY_R = 40, ENEMY_STAYS = 14, BULLET_SPEED = 750, BULLET_R = 8;
static constexpr int ENEMY_HITS = 2, ENEMY_POINTS = 50;

// Turns `angle` part of the way to the direction (x, y).
static void turnTo(float &angle, float x, float y, float part)
{
  const float off = atan2f(y, x) - angle;
  angle += atan2f(sinf(off), cosf(off)) * min(part, 1.0f);
}

bool BlasterBox::canBeHit() const { return gone == 0 && age > BOX_FADE / 2; }

float BlasterBox::scale() const
{
  if (age <= 0)
    return 0;
  float s = smooth(min(age / BOX_FADE, 1.0f)) * (1 - smooth(min(gone / BOX_FADE, 1.0f)));
  if (s <= 0)
    return 0;
  s = BOX_SMALLEST + (1 - BOX_SMALLEST) * s;
  return s * (1 + 0.25f * kick + 0.06f * sinf(age));
}

// ============================ State ============================

void BlasterGame::reset()
{
  debris.reset();
  x = W / 2;
  y = H * 0.7f;
  vx = vy = 0;
  faceX = time = sinceFlash = safe = 0;
  faceY = -1;
  angle = -PI / 2;
  timeLeft = ROUND_S;
  lives = LIVES;
  score = combo = 0;
  comboLeft = cooldown = 0;
  rockIn = 1;
  enemyIn = 2;
  target.on = false;
  for (SpaceRock &r : rocks)      r.on = false;
  for (BlasterEnemy &e : enemies)  e.hitsLeft = 0;
  for (SpaceBullet &s : shots)    s.life = 0;
  for (SpaceBullet &b : bullets)  b.life = 0;
  for (BlasterBox &b : boxes)      b.x = -W;         // out of the way of the others
  for (BlasterBox &b : boxes)      placeBox(b, 0);
  event = SpaceEvent::None;
}

int BlasterGame::multiplier() const { return combo ? min(1 + (combo - 1) / COMBO_STEP, (int)COMBO_MAX) : 1; }

float BlasterGame::pace() const { return PACE_END + (1 - PACE_END) * timeLeft / ROUND_S; }

float BlasterGame::intensity() const
{
  float v = 0.25f + 0.5f * (1 - timeLeft / ROUND_S);
  for (const BlasterEnemy &e : enemies)
    if (e.hitsLeft)
      v += 0.08f;
  return v;
}

void BlasterGame::award(float atX, float atY, int points)
{
  score += points;
  debris.label(atX, atY, points);
}

void BlasterGame::end()                             // out of time, or lives
{
  sinceFlash = 0;
  target.on = false;
  if (lives)
    return;
  debris.burst(x, y, 100, SpaceDebris::CHIPS, 500, 0);
  happened(SpaceEvent::Destroyed);
}

// ============================ Ship ============================

void BlasterGame::fly(int steerX, int steerY)
{
  if (steerX || steerY)
  {
    const float len = length(steerX, steerY);
    faceX = steerX / len;
    faceY = steerY / len;
  }
  const float speed = steerX || steerY ? SPEED : 0;
  vx += (faceX * speed - vx) * GRIP * DT;
  vy += (faceY * speed - vy) * GRIP * DT;
  x = limit(x + vx * DT, EDGE, W - EDGE);
  y = limit(y + vy * DT, EDGE, H - EDGE);
}

void BlasterGame::aim()
{
  const float oldX = target.x, oldY = target.y;
  const bool had = target.on;
  float best = 1e9f;
  target.on = false;
  // `weight`: how much further away it counts as
  const auto consider = [&](float atX, float atY, float r, float weight) {
    if (atX < 0 || atX > W || atY < 0 || atY > H)
      return;
    const float dx = atX - x, dy = atY - y, d = length(dx, dy) + 1, ahead = (dx * faceX + dy * faceY) / d;
    if (ahead < AIM_CONE)
      return;
    float cost = d * weight * (1.8f - ahead);
    if (had && length(atX - oldX, atY - oldY) < 40) // stays on what it was on, unless there's much better
      cost *= 0.7f;
    if (cost >= best)
      return;
    best = cost;
    target = {true, atX, atY, r};
  };
  for (const BlasterBox &b : boxes)
    if (b.canBeHit())
      consider(b.x, b.y, b.size, 1);
  for (const BlasterEnemy &e : enemies)
    if (e.hitsLeft)
      consider(e.x, e.y, ENEMY_R, 0.8f);
  for (const SpaceRock &r : rocks)                 // worth nothing: only when it gets close
    if (r.on)
      consider(r.x, r.y, r.r, length(r.x - x, r.y - y) < 330 ? 0.6f : 4);

  if (target.on)
    turnTo(angle, target.x - x, target.y - y, TURN * DT);
  else
    turnTo(angle, faceX, faceY, TURN * DT);
}

void BlasterGame::fire()
{
  SpaceBullet *shot = freePlace(shots);
  if (cooldown > 0 || over() || !shot)
    return;
  float dx = faceX, dy = faceY;
  if (target.on)
  {
    const float len = length(target.x - x, target.y - y) + 0.01f;
    dx = (target.x - x) / len;
    dy = (target.y - y) / len;
  }
  *shot = {x, y, dx * SHOT_SPEED, dy * SHOT_SPEED, SHOT_LIFE};
  cooldown = COOLDOWN;
  happened(SpaceEvent::Shot);
}

// ============================ Shots ============================

// Did a shot hit something on its way here?
bool BlasterGame::shotHits(const SpaceBullet &s, float fromX, float fromY)
{
  for (SpaceRock &r : rocks)
    if (r.on && passes(fromX, fromY, s.x, s.y, r.x, r.y, r.r * SpaceRock::HIT + SHOT_R))
    {
      breakRock(rocks, r, s.vx, s.vy);
      return true;
    }
  for (BlasterEnemy &e : enemies)
    if (e.hitsLeft && passes(fromX, fromY, s.x, s.y, e.x, e.y, ENEMY_R + SHOT_R))
    {
      if (--e.hitsLeft)
      {
        debris.sparks(e.x, e.y, 6, 280, 0);
        happened(SpaceEvent::Pop);
        return true;
      }
      debris.burst(e.x, e.y, ENEMY_R * 2, 24, 420, 0);
      award(e.x, e.y, ENEMY_POINTS);
      happened(SpaceEvent::Blast);
      return true;
    }
  for (BlasterBox &b : boxes)
    if (b.canBeHit() && passes(fromX, fromY, s.x, s.y, b.x, b.y, b.size + SHOT_R))
    {
      if (--b.hitsLeft)
      {
        b.kick = 1;
        award(b.x, b.y, HIT_POINTS);
        debris.sparks(s.x, s.y, 6, 280, 0);
        happened(SpaceEvent::Pop);
        return true;
      }
      const bool big = b.size > BOX_BIG;
      b.gone = 0.001f;
      combo++;
      comboLeft = COMBO_S;
      award(b.x, b.y, (big ? BIG_BOX_POINTS : BOX_POINTS) * multiplier());
      debris.burst(b.x, b.y, b.size, 12, 320, 0);
      happened(big ? SpaceEvent::BigRock : SpaceEvent::SmallRock);
      return true;
    }
  return false;
}

void BlasterGame::moveShots()
{
  for (SpaceBullet &s : shots)
  {
    if (s.life <= 0)
      continue;
    const float fromX = s.x, fromY = s.y;
    s.x += s.vx * DT;
    s.y += s.vy * DT;
    s.life -= DT;
    if (shotHits(s, fromX, fromY))
      s.life = 0;
    else if (s.x < 0 || s.x > W || s.y < 0 || s.y > H)
    {
      s.life = 0;                                   // a miss: that ends the combo
      combo = 0;
    }
  }
}

// ============================ Boxes and rocks ============================

void BlasterGame::placeBox(BlasterBox &b, float age)
{
  static constexpr int TRIES = 8;
  const float size = rnd(BOX_MIN, BOX_MAX), way = rnd(0, TWO_PI), speed = rnd(BOX_SPEED / 3, BOX_SPEED);
  float atX, atY;
  for (int i = 0; i < TRIES; i++)                   // away from the ship and the other boxes, if there's room
  {
    atX = rnd(size, W - size);
    atY = rnd(size, H - size);
    bool clear = length(atX - x, atY - y) > 250;
    for (const BlasterBox &o : boxes)
      if (&o != &b && length(atX - o.x, atY - o.y) < size + o.size + 40)
        clear = false;
    if (clear)
      break;
  }
  b = {atX, atY, cosf(way) * speed, sinf(way) * speed, size, rnd(0, TWO_PI), rnd(0, TWO_PI),
       rnd(-0.8f, 0.8f), rnd(-0.8f, 0.8f), age, 0, 0, (uint8_t)(size > BOX_BIG ? 2 : 1)};
}

void BlasterGame::moveBoxes()
{
  for (BlasterBox &b : boxes)
  {
    b.age += DT;
    b.kick = max(b.kick - 5 * DT, 0.0f);
    const float spin = b.gone > 0 ? 5 : 1;
    b.turn += b.turnSpeed * spin * DT;
    b.tilt += b.tiltSpeed * spin * DT;
    if (b.gone > 0)
    {
      b.gone += DT;
      if (b.gone >= BOX_FADE)
        placeBox(b, -BOX_DELAY);
      continue;
    }
    b.x += b.vx * DT;
    b.y += b.vy * DT;
    if (b.x < b.size) b.vx = fabsf(b.vx);
    if (b.y < b.size) b.vy = fabsf(b.vy);
    if (b.x > W - b.size) b.vx = -fabsf(b.vx);
    if (b.y > H - b.size) b.vy = -fabsf(b.vy);
  }
}

// They drift in from the sides, and out at the other.
void BlasterGame::moveRocks()
{
  int count = 0;
  for (const SpaceRock &r : rocks)
    count += r.on;
  rockIn -= DT;
  if (!over() && rockIn <= 0 && count < ROCKS_AT_ONCE)
  {
    rockIn = rnd(1, 2.4f) / pace();
    const bool small = chance(0.3f), left = chance(0.5f);
    const float r = small ? rnd(SpaceRock::SMALL_MIN, SpaceRock::SMALL_MAX) : rnd(SpaceRock::BIG_MIN, SpaceRock::BIG_MAX);
    const float spin = small ? 1.5f : 0.6f;
    if (SpaceRock *rock = freePlace(rocks))
      *rock = SpaceRock::make(left ? -r : W + r, H * rnd(0.12f, 0.88f), rnd(110, 230) * pace() * (left ? 1 : -1), rnd(-15, 15), r, rnd(-spin, spin));
  }
  for (SpaceRock &r : rocks)
  {
    if (!r.on)
      continue;
    r.x += r.vx * DT;
    r.y += r.vy * DT;
    r.angle += r.spin * DT;
    if (r.x < -r.r * 2 || r.x > W + r.r * 2 || r.y < -r.r * 2 || r.y > H + r.r * 2)
      r.on = false;
    else if (!over() && length(r.x - x, r.y - y) < r.r * SpaceRock::HIT + SHIP_R * 0.7f)
    {
      lives = 0;
      end();
    }
  }
}

// ============================ Enemies ============================

// They come in from the top, move about up there shooting at the ship, and leave after a while.
void BlasterGame::moveEnemies()
{
  const auto wander = [](BlasterEnemy &e) {
    e.toX = W * rnd(0.1f, 0.9f);
    e.toY = H * rnd(0.12f, 0.45f);
    e.moveIn = rnd(3, 5);
  };
  enemyIn -= DT;
  for (BlasterEnemy &e : enemies)
  {
    if (!e.hitsLeft)
    {
      if (over() || enemyIn > 0)
        continue;
      enemyIn = rnd(4, 6.5f) / pace();
      e = {(uint8_t)ENEMY_HITS, W * rnd(0.15f, 0.85f), -40, 0, 0, 0, 0, PI / 2, 0, 1.6f, 0};
      wander(e);
      happened(SpaceEvent::Warning);
    }
    e.age += DT;
    e.moveIn -= DT;
    const bool leaving = e.age > ENEMY_STAYS || over();
    if (leaving)
    {
      e.toX = e.x;
      e.toY = -140;
    }
    else if (e.moveIn <= 0)
      wander(e);
    e.vx += ((e.toX - e.x) * 14 - e.vx * 6) * DT;
    e.vy += ((e.toY - e.y) * 14 - e.vy * 6) * DT;
    e.x += e.vx * DT;
    e.y += e.vy * DT;
    if (leaving && e.y < -60)
    {
      e.hitsLeft = 0;
      continue;
    }
    turnTo(e.angle, x - e.x, y - e.y, 6 * DT);
    e.fireIn -= DT;
    SpaceBullet *bullet = freePlace(bullets);
    if (leaving || e.fireIn > 0 || e.y < 30 || !bullet)
      continue;
    const float at = e.angle + rnd(-0.08f, 0.08f);
    *bullet = {e.x + cosf(e.angle) * ENEMY_R, e.y + sinf(e.angle) * ENEMY_R, cosf(at) * BULLET_SPEED, sinf(at) * BULLET_SPEED, 4};
    e.fireIn = rnd(0.9f, 1.7f) / pace();
    happened(SpaceEvent::EnemyShot);
  }
}

void BlasterGame::moveBullets()
{
  for (SpaceBullet &b : bullets)
  {
    if (b.life <= 0)
      continue;
    const float fromX = b.x, fromY = b.y;
    b.x += b.vx * DT;
    b.y += b.vy * DT;
    b.life -= DT;
    if (b.x < 0 || b.x > W || b.y < 0 || b.y > H)
    {
      b.life = 0;
      continue;
    }
    // One of the ship's shots stops it.
    for (SpaceBullet &s : shots)
      if (!s.gone() && s.meets(b, SHOT_R * 2.5f))
      {
        s.life = b.life = 0;
        debris.sparks(b.x, b.y, 8, 220, 0);
        happened(SpaceEvent::Pop);
        break;
      }
    for (SpaceRock &r : rocks)
      if (b.life > 0 && r.on && passes(fromX, fromY, b.x, b.y, r.x, r.y, r.r * SpaceRock::HIT + BULLET_R))
      {
        b.life = 0;
        breakRock(rocks, r, b.vx, b.vy);
        break;
      }
    // Boxes don't stop it.
    if (b.life <= 0 || over() || safe > 0 || !passes(fromX, fromY, b.x, b.y, x, y, SHIP_R + BULLET_R))
      continue;
    b.life = 0;
    safe = SAFE_S;
    if (--lives == 0)
    {
      end();
      continue;
    }
    debris.sparks(x, y, 10, 280, 0);
    happened(SpaceEvent::Saved);
  }
}

// ============================ Step ============================

void BlasterGame::step(int steerX, int steerY, bool firing)
{
  time += DT;
  sinceFlash += DT;
  if (!over())
  {
    timeLeft = max(timeLeft - DT, 0.0f);
    if (timeLeft <= 0)
      end();
  }
  if (!over())
  {
    safe = max(safe - DT, 0.0f);
    cooldown = max(cooldown - DT, 0.0f);
    comboLeft = max(comboLeft - DT, 0.0f);
    if (comboLeft <= 0)
      combo = 0;
    fly(steerX, steerY);
    aim();
    if (firing)
      fire();
  }
  moveShots();
  moveBoxes();
  moveRocks();
  moveEnemies();
  moveBullets();
  debris.step(DT, 0, 0);
}
