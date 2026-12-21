#include "ui/pages/about_page.h"
#include "ui/widgets/info.h"
#include "ui/widgets/widget.h"
#include "ui/anim/anim.h"
#include "config/board.h"
#include "config/version.h"
#include <esp_timer.h>

static constexpr uint32_t REFRESH_MS = 1000;

static String version() { return FW_VERSION; }
static String board() { return BOARD_NAME; }

static String uptime()
{
  const uint32_t s = esp_timer_get_time() / 1000000;   // not millis(): that starts over after 49 days
  char buf[16];
  if (s < 3600)
    snprintf(buf, sizeof buf, "%um %us", (unsigned)(s / 60), (unsigned)(s % 60));
  else if (s < 86400)
    snprintf(buf, sizeof buf, "%uh %um", (unsigned)(s / 3600), (unsigned)(s / 60 % 60));
  else
    snprintf(buf, sizeof buf, "%ud %uh", (unsigned)(s / 86400), (unsigned)(s / 3600 % 24));
  return buf;
}

static String freeMemory() { return String(ESP.getFreeHeap() / 1024) + " KB"; }

static const InfoRow ROWS[] = {
  {"Version", version},
  {"Board", board},
  {"Uptime", uptime},
  {"Free memory", freeMemory},
};

static void draw()
{
  infoDraw(ROWS, ITEM_COUNT(ROWS));
  animRequestFrameIn(REFRESH_MS);
}

const Page aboutPage = {"About", draw, nullptr, nullptr};
