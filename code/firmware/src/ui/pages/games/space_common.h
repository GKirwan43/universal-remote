#pragma once
#include <stdint.h>
#include "ui/pages/games/space_debris.h"

// What the rules of the two space games, Glider and Box Blaster, share. Neither game knows the other: what both
// need is in the space_* files. Both are ports of web games, and keep their units, UNITS to a pixel here, so
// that their speeds and spacings carry over. Times are in seconds.
namespace space
{
  constexpr int UNITS = 14;                         // to a pixel
  constexpr int FIELD_W = 128, FIELD_H = 48;        // in pixels
  constexpr int STEP_MS = 36;
  constexpr float STEP_S = STEP_MS / 1000.0f;

  float rnd(float from, float to);
  bool chance(float p);                             // true this often, 0..1
  float limit(float v, float low, float high);
  float length(float x, float y);
  float smooth(float t);                            // 0..1, starting and ending gently

  // Does the way from (x0, y0) to (x1, y1) pass within r of (cx, cy)? Shots move too far in a step to
  // look only at where they end up.
  bool passes(float x0, float y0, float x1, float y1, float cx, float cy, float r);

  // A list has a fixed number of places: one that is free, or null.
  template <typename T, int N>
  T *freePlace(T (&list)[N])
  {
    for (T &t : list)
      if (t.gone())
        return &t;
    return nullptr;
  }
}

struct SpaceRock
{
  // A shot splits a big one in two, and destroys a small one.
  static constexpr float BIG_MIN = 45, BIG_MAX = 65, SMALL_MIN = 26, SMALL_MAX = 34;
  static constexpr float HIT = 0.85f;               // of its size, for hitting things

  bool on;
  float x, y, vx, vy, r, angle, spin;
  uint8_t shape;

  static SpaceRock make(float x, float y, float vx, float vy, float r, float spin);   // turned and shaped at random
  bool gone() const { return !on; }
  bool big() const { return r > SMALL_MAX; }
  SpaceRock half(float dirX, float dirY, int side) const;   // the two, side -1 and 1, fly apart either side of (dirX, dirY)
};

struct SpaceBullet                                  // or one of the ship's shots
{
  float x, y, vx, vy, life;                         // gone when life <= 0

  bool gone() const { return life <= 0; }
  bool meets(const SpaceBullet &b, float r) const;  // did they pass within r of each other in the step both have just made?
};

// What happened in a step, for the sounds; the most important last.
// (Launch and RoundStart are the pages', for the start of a run of Glider and a round of Box Blaster.)
enum class SpaceEvent : uint8_t { None, Shot, RapidShot, Pop, EnemyShot, SmallRock, BigRock, Coin, Thaw, Freeze, Boost, Warning,
                                  GotShield, GotRapid, GotRepel, GotLife, AmmoUp, Blast, Saved, Launch, RoundStart, Destroyed };

// What both games are built on.
struct SpaceGame
{
  SpaceDebris debris;

  SpaceEvent takeEvent();                           // the most important one since the last call

protected:
  SpaceEvent event;

  void happened(SpaceEvent e) { if (e > event) event = e; }

  // Bursts a rock hit by something flying at (byVx, byVy). A big one leaves two halves in `rocks`, flying
  // apart either side of that; not if it is (0, 0).
  template <int N>
  void breakRock(SpaceRock (&rocks)[N], SpaceRock &rock, float byVx, float byVy)
  {
    const SpaceRock old = rock;
    rock.on = false;
    burst(old);
    const float speed = space::length(byVx, byVy);
    if (!old.big() || speed == 0)
      return;
    for (int side = -1; side <= 1; side += 2)
      if (SpaceRock *place = space::freePlace(rocks))
        *place = old.half(byVx / speed, byVy / speed, side);
  }

private:
  void burst(const SpaceRock &rock);
};
