#include <Arduino.h>
#include "drivers/buttons.h"
#include "drivers/sound.h"
#include "ui/ui.h"
#include "ui/pages/menu_page.h"
#include "ui/pages/setup_page.h"
#include "net/wifi_mgr.h"
#include "net/portal.h"
#include "store/settings_store.h"

void setup()
{
  Serial.begin(115200);
  delay(1500); // let USB CDC come up
  Serial.println("Remote firmware booted");

  buttonsBegin();
  soundBegin();
  uiBegin();
  wifiBegin();
  portalBegin();

  // Placeholder until the battery gauge exists. (Wi-Fi bars come from wifiUpdate().)
  uiStatus.batteryPct = 80;

  // Until setup is finished (first Wi-Fi connected), the device only shows "please connect".
  uiSetRoot(storeSetupDone() ? &menuPage : &setupPage);
  uiRender();
}

static constexpr uint32_t FRAME_MS = 33; // ~30 fps while animating
static uint32_t lastFrame = 0;

void loop()
{
  soundUpdate();
  portalUpdate();
  bool dirty = wifiUpdate();

  // Setup just finished: move on to the menu.
  if (uiPage() == &setupPage && storeSetupDone())
  {
    uiSetRoot(&menuPage);
    dirty = true;
  }

  Button b = buttonsPoll();
  if (b != BTN_NONE)
  {
    uiHandle(b);
    dirty = true;
  }
  // Idle = no redraws (saves power); animating = steady frame rate.
  if (uiAnimating() && millis() - lastFrame >= FRAME_MS)
    dirty = true;
  if (uiWakeDue())        // a page asked to be redrawn later (a clock, a network poll)
    dirty = true;

  if (dirty)
  {
    uiRender();
    lastFrame = millis();
  }

  // Without a pause the loop spins flat out even when idle, starving the network worker tasks
  // and FreeRTOS's idle task (which is where the CPU saves power). 1 ms is far below anything
  // the buttons, sound or frame timing can notice.
  delay(1);
}
