#include "drivers/restart.h"
#include <Arduino.h>
#include <atomic>

static constexpr uint32_t RESTART_MS = 2000;

static std::atomic<uint32_t> at{0};   // millis() to restart at, 0 = not asked for

void restartDevice() { at = max<uint32_t>(1, millis() + RESTART_MS); }

bool restartPending() { return at != 0; }

void restartUpdate()
{
  if (at && (int32_t)(millis() - at) >= 0)
    ESP.restart();
}
