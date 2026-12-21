#include "ui/pages/games/space_debris.h"
#include "ui/pages/games/space_common.h"
#include <Arduino.h>

using space::rnd;

static constexpr float CHIP_S      = 0.8f;    // the longest a chip lasts
static constexpr float CHIP_SLOW   = 1.9f;    // how quickly chips lose their speed, per second
static constexpr float LABEL_CARRY = 0.9f;
static constexpr float LABEL_RISE  = 110;     // per second

void SpaceDebris::reset()
{
  for (Chip &c : chips)   c.life = 0;
  for (Ring &r : rings)   r.age = RING_S;
  for (Label &l : labels) l.age = LABEL_S;
  nextChip = nextRing = nextLabel = 0;
}

void SpaceDebris::step(float dt, float shipVx, float shipVy)
{
  const float keep = 1 - CHIP_SLOW * dt;
  for (Chip &c : chips)
  {
    if (c.life <= 0)
      continue;
    c.x += (c.vx + c.carry * shipVx) * dt;
    c.y += (c.vy + c.carry * shipVy) * dt;
    c.vx *= keep;
    c.vy *= keep;
    c.life -= dt;
  }
  for (Ring &r : rings)
  {
    r.age += dt;
    r.x += r.carry * shipVx * dt;
    r.y += r.carry * shipVy * dt;
  }
  for (Label &l : labels)
  {
    l.age += dt;
    l.x += LABEL_CARRY * shipVx * dt;
    l.y += (LABEL_CARRY * shipVy - LABEL_RISE) * dt;
  }
}

void SpaceDebris::sparks(float x, float y, int count, float speed, float carry)
{
  for (int i = 0; i < count; i++)
  {
    const float angle = rnd(0, TWO_PI), v = rnd(0.2f, 1) * speed;
    chips[nextChip] = {x, y, cosf(angle) * v, sinf(angle) * v, carry, rnd(0.3f, 1) * CHIP_S};
    nextChip = (nextChip + 1) % CHIPS;
  }
}

void SpaceDebris::burst(float x, float y, float radius, int count, float speed, float carry)
{
  sparks(x, y, count, speed, carry);
  rings[nextRing] = {x, y, carry, radius, 0};
  nextRing = (nextRing + 1) % RINGS;
}

void SpaceDebris::label(float x, float y, int points)
{
  labels[nextLabel] = {x, y, 0, points};
  nextLabel = (nextLabel + 1) % LABELS;
}
