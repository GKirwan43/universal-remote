#include <Arduino.h>
#include "drivers/buttons.h"
#include "drivers/display.h"
#include "drivers/sound.h"
#include "drivers/restart.h"
#include "ui/ui.h"
#include "ui/widgets/modal.h"
#include "ui/pages/menu_page.h"
#include "ui/pages/setup_page.h"
#include "net/wifi_mgr.h"
#include "net/portal.h"
#include "net/updater.h"
#include "store/settings_store.h"

void setup()
{
  Serial.begin(115200);
  buttonsBegin();
  soundBegin();
  uiBegin();
  uiLoading(1500);          // also lets USB CDC come up, so the messages from here on are seen
  Serial.println("Remote firmware booted");
  displayLogBus();
  wifiBegin();
  portalBegin();

  // Placeholder until the battery gauge exists. (Wi-Fi bars come from wifiUpdate().)
  uiStatus.batteryPct = 80;

  // Until setup is finished (first Wi-Fi connected), the device only shows "please connect".
  uiSetRoot(storeSetupDone() ? &menuPage : &setupPage);
  const String updated = updaterBootMessage();
  if (updated.length())
    modalShow(updated);
  uiRender();
}

static uint32_t lastFrame = 0;

void loop()
{
  soundUpdate();
  portalUpdate();
  restartUpdate();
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
  if (uiAnimating() && millis() - lastFrame >= UI_FRAME_MS)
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
