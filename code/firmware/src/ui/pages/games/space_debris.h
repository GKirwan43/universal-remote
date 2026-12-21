#pragma once
#include <stdint.h>

// What flies off things that are hit in Glider and Box Blaster: chips, rings, and the points earned. Only for show.
// Each kind has a fixed number of places, and a new one takes the oldest's.
struct SpaceDebris
{
  struct Chip  { float x, y, vx, vy, carry, life; };   // carry: how much of the ship's speed it shares
  struct Ring  { float x, y, carry, size, age; };
  struct Label { float x, y, age; int points; };

  static constexpr int CHIPS = 48, RINGS = 4, LABELS = 3;
  static constexpr float RING_S = 0.4f, LABEL_S = 1;   // how long they last
  Chip chips[CHIPS];                                   // gone when life <= 0
  Ring rings[RINGS];                                   // gone when age >= RING_S
  Label labels[LABELS];                                // gone when age >= LABEL_S

  void reset();
  void step(float dt, float shipVx, float shipVy);
  // `count` chips and a ring from something `radius` in size. With carry near 1 it stays in view as the
  // ship flies on.
  void burst(float x, float y, float radius, int count, float speed, float carry);
  void sparks(float x, float y, int count, float speed, float carry);   // chips only
  void label(float x, float y, int points);

private:
  uint8_t nextChip, nextRing, nextLabel;
};
