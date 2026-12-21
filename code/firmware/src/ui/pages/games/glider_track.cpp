#include "ui/pages/games/glider_track.h"
#include <math.h>

// Waypoints of the middle line: how far apart, and how far above or below 0.
static constexpr float MID_SPACING = 1700, MID_SWING = 240;
// Each wall also strays from the middle line on its own.
static constexpr float TOP_SPACING = 1150, BOTTOM_SPACING = 1495, WALL_SWING = 50;
// The width swells and pinches. Mostly it stays between MIN and USUAL; only the top of the random range
// (above USUAL_SHARE) goes on up to WIDTH_MAX, so big stretches are rare.
static constexpr float WIDTH_SPACING = 5000, WIDTH_MIN = 0.8f, WIDTH_USUAL = 1.45f, USUAL_SHARE = 0.85f;

static constexpr uint32_t SALT_WIDTH = 0x1c2b3a5, SALT_TOP = 0x2f6b1d3, SALT_BOTTOM = 0x7a41c95;

// The same value in 0..1 every time for a waypoint and seed.
static float hash(int32_t index, uint32_t seed)
{
  uint32_t h = (uint32_t)index * 374761393u + seed * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  h ^= h >> 16;
  return (h >> 8) / 16777216.0f;
}

// Eases between the random values (0..1) of the waypoints either side of x.
static float wander(float x, float spacing, uint32_t seed)
{
  const float t = x / spacing, index = floorf(t), u = t - index;
  const float a = hash((int32_t)index, seed), b = hash((int32_t)index + 1, seed);
  return a + (b - a) * u * u * (3 - 2 * u);
}

float GliderTrack::mid(float x) const { return (wander(x, MID_SPACING, seed) * 2 - 1) * MID_SWING; }

float GliderTrack::width(float x) const
{
  constexpr float RATE = (WIDTH_USUAL - WIDTH_MIN) / USUAL_SHARE;
  const float v = wander(x, WIDTH_SPACING, seed ^ SALT_WIDTH);
  if (v < USUAL_SHARE)
    return WIDTH_MIN + v * RATE;
  // Goes on at the same rate and then gathers speed, so there's no kink.
  constexpr float SLOPE = RATE * (1 - USUAL_SHARE);
  const float u = (v - USUAL_SHARE) / (1 - USUAL_SHARE);
  return WIDTH_USUAL + SLOPE * u + (WIDTH_MAX - WIDTH_USUAL - SLOPE) * u * u;
}

void GliderTrack::walls(float x, float &top, float &bottom) const
{
  const float m = mid(x), half = HALF * width(x);
  top    = m - half - (wander(x, TOP_SPACING, seed ^ SALT_TOP) * 2 - 1) * WALL_SWING;
  bottom = m + half + (wander(x, BOTTOM_SPACING, seed ^ SALT_BOTTOM) * 2 - 1) * WALL_SWING;
}

float GliderTrack::slope(float x) const { return (mid(x + 10) - mid(x - 10)) / 20; }
