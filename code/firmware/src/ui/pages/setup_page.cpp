#include "ui/pages/setup_page.h"
#include "ui/layout.h"
#include "ui/text.h"
#include "net/wifi_mgr.h"
#include <stdio.h>

static constexpr int LINE_GAP = 4;   // px between lines

static void draw()
{
  char quoted[48];
  snprintf(quoted, sizeof(quoted), "\"%s\"", wifiApSsid());
  const char *lines[] = {"Connect to", quoted, "to set up."};
  constexpr int N = sizeof lines / sizeof lines[0];
  // Height of the visible ink: full lines, except the last one's empty descender row.
  constexpr int blockH = (N - 1) * (FONT_H + LINE_GAP) + FONT_INK_H;

  int y = BODY_Y + (BODY_H - blockH + 1) / 2;
  for (const char *line : lines)
  {
    printCentred(line, y);
    y += FONT_H + LINE_GAP;
  }
}

const Page setupPage = {"Setup", draw, nullptr, nullptr, Header::TitleOnly};
