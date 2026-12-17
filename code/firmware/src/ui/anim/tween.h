#pragma once
#include <Arduino.h>

// Integer tweening. Easing works on progress 0..256 (8.8 fixed point) so it is cheap on the
// FPU-less ESP32-C3. An easing may return values outside 0..256 (overshoot).
using EaseFn = int (*)(int t);

inline int easeOut(int t)               // fast start, soft landing (cubic)
{
  int u = 256 - t;
  return 256 - ((u * u * u) >> 16);
}

inline int easeInOut(int t)
{
  if (t < 128)
    return (4 * t * t * t) >> 16;
  int u = 256 - t;
  return 256 - ((4 * u * u * u) >> 16);
}

inline int easeOutBack(int t)           // overshoots past the target, then settles: the "pop"
{
  constexpr int C1 = 435, C3 = 691;     // 1.70158 and 2.70158 in 8.8
  int x = t - 256;
  int x2 = (x * x) >> 8;
  int x3 = (x2 * x) >> 8;
  return 256 + ((C3 * x3) >> 8) + ((C1 * x2) >> 8);
}

// Out-and-back: rises quickly to 256 at a quarter of the way, then eases back to 0.
// With it a tween goes from -> to -> from and rests at `from`.
inline int easeBump(int t)
{
  if (t < 64)
  {
    int u = 256 - t * 4;
    return 256 - ((u * u) >> 8);
  }
  int v = ((t - 64) * 256) / 192;      // 0..256 over the remaining three quarters
  return 256 - easeInOut(v);
}

// Moves one integer from `from` to `to` over `dur` ms. Idle tweens rest where the easing ends
// (`to` for every easing except easeBump, which returns to `from`).
struct Tween
{
  int16_t from = 0, to = 0;
  uint16_t dur = 0;
  uint32_t start = 0;
  EaseFn ease = easeOut;

  void set(int v) { from = to = v; dur = 0; }
  void run(int f, int t, uint16_t ms, EaseFn e = easeOut)
  {
    from = f; to = t; dur = ms; start = millis(); ease = e;
  }
  bool active() const { return dur && (uint32_t)(millis() - start) < dur; }
  int value() const
  {
    if (!dur)
      return to;
    int t = active() ? (int)(((uint32_t)(millis() - start) * 256) / dur) : 256;
    return from + (((to - from) * ease(t)) >> 8);
  }
};
