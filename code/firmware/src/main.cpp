#include <Arduino.h>
#include "drivers/buttons.h"
#include "drivers/sound.h"
#include "ui/ui.h"
#include "ui/pages/menu_page.h"

void setup()
{
  Serial.begin(115200);
  delay(1500); // let USB CDC come up
  Serial.println("Remote firmware booted");

  buttonsBegin();
  soundBegin();
  uiBegin();

  // Placeholder status until Wi-Fi and the battery gauge exist.
  uiStatus.wifiBars = 3;
  uiStatus.batteryPct = 80;

  uiSetRoot(&menuPage);
  uiRender();
}

static constexpr uint32_t FRAME_MS = 33; // ~30 fps while animating
static uint32_t lastFrame = 0;

void loop()
{
  soundUpdate();
  bool dirty = false;

  Button b = buttonsPoll();
  if (b != BTN_NONE)
  {
    uiHandle(b);
    dirty = true;
  }
  // Idle = no redraws (saves power); animating = steady frame rate.
  if (uiAnimating() && millis() - lastFrame >= FRAME_MS)
    dirty = true;

  if (dirty)
  {
    uiRender();
    lastFrame = millis();
  }
}
