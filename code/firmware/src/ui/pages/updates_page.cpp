#include "ui/pages/updates_page.h"
#include "ui/layout.h"
#include "ui/text.h"
#include "ui/widgets/info.h"
#include "ui/widgets/loader.h"
#include "ui/widgets/modal.h"
#include "ui/widgets/widget.h"
#include "ui/anim/anim.h"
#include "drivers/display.h"
#include "config/version.h"
#include "net/updater.h"

static constexpr uint32_t PROGRESS_MS = 200;      // between redraws while installing
static constexpr int BAR_X = 8, BAR_W = SCREEN_W - 2 * BAR_X, BAR_H = 10;
static constexpr int BAR_GAP = 5;                 // between the bar and the percentage
static constexpr int NOTE_GAP = 7;                // between the percentage and the note
// The three together are centred between the header's text and the bottom of the screen.
static constexpr int BLOCK_H = BAR_H + BAR_GAP + FONT_INK_H + NOTE_GAP + FONT_INK_H;
static constexpr int BAR_Y = (HEADER_INK_END + SCREEN_H - BLOCK_H) / 2;
static constexpr int PCT_Y = BAR_Y + BAR_H + BAR_GAP, NOTE_Y = PCT_Y + FONT_INK_H + NOTE_GAP;

static bool confirming;                           // "Install?" is showing

static String installed() { return FW_VERSION; }
static String status() { return updaterState() == UpdateState::Available ? "Update ready" : "Up to date"; }

static const InfoRow ROWS[] = {
  {"Installed", installed},
  {"Latest", updaterLatest},
  {"Status", status},
};

static void drawProgress()
{
  const int pct = updaterProgress();
  auto &d = display();
  d.drawRoundRect(BAR_X, BAR_Y, BAR_W, BAR_H, 2, SSD1306_WHITE);
  d.fillRect(BAR_X + 2, BAR_Y + 2, (BAR_W - 4) * pct / 100, BAR_H - 4, SSD1306_WHITE);
  printCentred((String(pct) + "%").c_str(), PCT_Y);
  printCentred("Keep it plugged in", NOTE_Y);
  animRequestFrameIn(PROGRESS_MS);
}

static void draw()
{
  const UpdateState s = updaterState();
  if (s != UpdateState::Available)
    confirming = false;                           // the website got there first
  switch (s)
  {
    case UpdateState::Idle:
    case UpdateState::Checking:
      loaderDraw();
      animRequestFrame();
      break;
    case UpdateState::UpToDate:
      infoDraw(ROWS, ITEM_COUNT(ROWS), "Check");
      break;
    case UpdateState::Available:
      if (confirming)
        modalBox({"Plug the remote in", "before installing."}, "Install");
      else
        infoDraw(ROWS, ITEM_COUNT(ROWS), "Install");
      break;
    case UpdateState::Installing:
      drawProgress();
      break;
    case UpdateState::Installed:
      break;                                      // restarting: ui.cpp shows that
    case UpdateState::Failed:
      modalShow(updaterError(), true);
      break;
  }
}

static void onButton(Button b)
{
  if (b != BTN_CENTRE)
    return;
  if (updaterState() == UpdateState::UpToDate)
    updaterCheck();
  else if (updaterState() == UpdateState::Available)
  {
    if (confirming)
      updaterInstall();
    confirming = !confirming;
  }
}

// There is no way out of the page: the device restarts when this is done.
static bool updating() { return updaterState() == UpdateState::Installing; }

static const char *soloTitle() { return updating() ? "Updating" : nullptr; }

static bool onBack()
{
  if (confirming)
  {
    confirming = false;
    return true;
  }
  return updating();
}

static void onEnter()
{
  confirming = false;
  updaterCheck();
}

const Page updatesPage = {"Updates", draw, onButton, onEnter, Header::Full, onBack, soloTitle};
