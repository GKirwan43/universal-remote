#include "ui/pages/games/space_common.h"
#include <Arduino.h>

namespace space
{

float rnd(float from, float to) { return from + (to - from) * random(0x10000) / 65536.0f; }
bool chance(float p) { return rnd(0, 1) < p; }
float limit(float v, float low, float high) { return v < low ? low : v > high ? high : v; }
float length(float x, float y) { return sqrtf(x * x + y * y); }
float smooth(float t) { return t * t * (3 - 2 * t); }

bool passes(float x0, float y0, float x1, float y1, float cx, float cy, float r)
{
  const float dx = x1 - x0, dy = y1 - y0, len2 = dx * dx + dy * dy;
  const float t = len2 > 0 ? limit(((cx - x0) * dx + (cy - y0) * dy) / len2, 0, 1) : 0;
  const float offX = x0 + dx * t - cx, offY = y0 + dy * t - cy;
  return offX * offX + offY * offY < r * r;
}

}

using namespace space;

SpaceRock SpaceRock::make(float x, float y, float vx, float vy, float r, float spin)
{
  return {true, x, y, vx, vy, r, rnd(0, TWO_PI), spin, (uint8_t)random(256)};
}

SpaceRock SpaceRock::half(float dirX, float dirY, int side) const
{
  static constexpr float APART = 150;               // per second
  return make(x - dirY * side * r * 0.8f, y + dirX * side * r * 0.8f,
              vx + (dirX * 0.3f - dirY * side) * APART, vy + (dirY * 0.3f + dirX * side) * APART,
              rnd(SMALL_MIN, SMALL_MAX), rnd(-1.5f, 1.5f));
}

bool SpaceBullet::meets(const SpaceBullet &b, float r) const   // both move, so: its way as seen from the other
{
  const float nowX = x - b.x, nowY = y - b.y;
  return passes(nowX - (vx - b.vx) * STEP_S, nowY - (vy - b.vy) * STEP_S, nowX, nowY, 0, 0, r);
}

SpaceEvent SpaceGame::takeEvent()
{
  const SpaceEvent e = event;
  event = SpaceEvent::None;
  return e;
}

void SpaceGame::burst(const SpaceRock &rock)
{
  debris.burst(rock.x, rock.y, rock.r, rock.big() ? 12 : 7, rock.r * 6, 0);
  happened(rock.big() ? SpaceEvent::BigRock : SpaceEvent::SmallRock);
}
