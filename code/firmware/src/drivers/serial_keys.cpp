#include <Arduino.h>
#include "drivers/serial_keys.h"

// Serial has no key-up, so a held key arrives as the OS auto-repeat: one key, a pause
// (~250-1000 ms), then the same key every ~30 ms. To act once per real press:
//   - a key different from the last one fires at once;
//   - the same key again within REPEAT_GAP_MS is auto-repeat and is dropped;
//   - the same key after a longer gap is either a re-tap or the first auto-repeat, so it
//     waits REPEAT_GAP_MS: if more of it follows, it was a hold and is dropped, else it fires.
static constexpr uint32_t REPEAT_GAP_MS = 150;

static Button   lastKey = BTN_NONE;
static uint32_t lastAt = 0;               // when it last arrived, auto-repeats included

static Button readKey()
{
  static int esc = 0; // 0 = normal, 1 = got ESC, 2 = got ESC [
  while (Serial.available())
  {
    int c = Serial.read();
    if (esc == 1) { esc = (c == '[' || c == 'O') ? 2 : 0; continue; }
    if (esc == 2)
    {
      esc = 0;
      switch (c)
      {
        case 'A': return BTN_UP;
        case 'B': return BTN_DOWN;
        case 'C': return BTN_RIGHT;
        case 'D': return BTN_LEFT;
      }
      continue;
    }
    switch (c)
    {
      case 0x1B: esc = 1; break;
      case 'w': case 'W': return BTN_UP;
      case 's': case 'S': return BTN_DOWN;
      case 'a': case 'A': return BTN_LEFT;
      case 'd': case 'D': return BTN_RIGHT;
      case 13: return BTN_CENTRE;         // Enter; the LF that may follow is not a mapped key
      case 8: case 127: case 'b': case 'B': return BTN_BACK;
    }
  }
  return BTN_NONE;
}

Button serialKeysPoll()
{
  static Button   pending = BTN_NONE;     // same-key press waiting to prove it is not a hold
  static uint32_t pendingAt = 0;
  static Button   queued = BTN_NONE;      // a new key that arrived while one was pending

  const uint32_t now = millis();
  if (queued != BTN_NONE)
  {
    Button b = queued;
    queued = BTN_NONE;
    return b;
  }

  Button k = readKey();
  if (k == BTN_NONE)
  {
    if (pending != BTN_NONE && now - pendingAt >= REPEAT_GAP_MS)
    {
      Button b = pending;                 // nothing followed: it was a re-tap
      pending = BTN_NONE;
      return b;
    }
    return BTN_NONE;
  }

  if (k == lastKey)
  {
    const bool repeating = now - lastAt < REPEAT_GAP_MS;
    lastAt = now;
    if (repeating)
      pending = BTN_NONE;                 // key is held: drop the repeat (and any pending one)
    else
    {
      pending = k;
      pendingAt = now;
    }
    return BTN_NONE;
  }

  lastKey = k;
  lastAt = now;
  if (pending != BTN_NONE)                // a different key settles the pending one as a tap
  {
    Button b = pending;
    pending = BTN_NONE;
    queued = k;
    return b;
  }
  return k;
}

bool serialKeyHeld(Button b) { return b == lastKey && millis() - lastAt < REPEAT_GAP_MS; }
