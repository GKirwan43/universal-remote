#include <Arduino.h>
#include "drivers/buttons.h"
#include "drivers/serial_keys.h"
#include "config/board.h"

static constexpr uint32_t DEBOUNCE_MS = 25;

static bool     stable[BTN_COUNT];      // debounced state, true = pressed
static bool     lastRaw[BTN_COUNT];
static uint32_t changedAt[BTN_COUNT];

void buttonsBegin()
{
  for (int i = 0; i < BTN_COUNT; i++)
  {
    if (BTN_PINS[i] >= 0)
      pinMode(BTN_PINS[i], INPUT_PULLUP);
    stable[i] = lastRaw[i] = false;
    changedAt[i] = 0;
  }
}

Button buttonsPoll()
{
  Button k = serialKeysPoll();
  if (k != BTN_NONE)
    return k;

  uint32_t now = millis();
  for (int i = 0; i < BTN_COUNT; i++)
  {
    if (BTN_PINS[i] < 0)
      continue; // pin not assigned yet
    bool raw = digitalRead(BTN_PINS[i]) == LOW;
    if (raw != lastRaw[i])
    {
      lastRaw[i] = raw;
      changedAt[i] = now;
    }
    else if (raw != stable[i] && now - changedAt[i] >= DEBOUNCE_MS)
    {
      stable[i] = raw;
      if (raw)
        return (Button)i; // report on press, not release
    }
  }
  return BTN_NONE;
}

bool buttonHeld(Button b) { return b != BTN_NONE && (stable[b] || serialKeyHeld(b)); }
