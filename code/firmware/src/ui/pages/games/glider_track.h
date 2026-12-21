#pragma once
#include <stdint.h>

// The winding track Glider is flown along. Nothing is stored: it is worked out from the seed, so it
// goes on forever. Distances are in world units (see glider_game.h); y grows downwards.
struct GliderTrack
{
  static constexpr float HALF      = 320;     // usual half-height
  static constexpr float WIDTH_MAX = 3;       // widest it gets, times HALF

  uint32_t seed;

  float mid(float x) const;                   // its middle line
  float width(float x) const;                 // times HALF
  void walls(float x, float &top, float &bottom) const;
  float slope(float x) const;                 // of the middle line: down per unit to the right
};
