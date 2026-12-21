#include "ui/pages/spotify_page.h"
#include "ui/widgets/loader.h"
#include "ui/widgets/modal.h"
#include "ui/widgets/marquee.h"
#include "ui/layout.h"
#include "ui/text.h"
#include "ui/anim/anim.h"
#include "drivers/display.h"
#include "drivers/sound.h"
#include "net/spotify/spotify_auth.h"
#include "net/spotify/spotify_player.h"
#include "net/wifi_mgr.h"

// Spotify is asked one thing at a time (see net/spotify/spotify_player); a button press while it's
// busy waits as `pending` (the latest press wins) and goes as soon as it's free.

static constexpr uint32_t POLL_MS = 5000;           // re-read the player this often while the page is open
static constexpr uint32_t POLL_UNNAMED_MS = 2000;   // the same while the DJ talks or an advert plays: they're short
static constexpr uint32_t BUSY_CHECK_MS = 100;      // while waiting on Spotify
static constexpr uint32_t WAIT_CHECK_MS = 1000;     // while waiting for Wi-Fi or setup

static const char *const NO_WIFI = "No Wi-Fi.";

static bool known;                     // `player` has been read since Spotify was opened
static bool failed;                    // the first read failed: nothing more until the page is reopened
static SpPlayer player;                // last read, adjusted locally right after a press
static uint32_t playerAt;              // millis() that `player` is from
static uint32_t lastPoll;

static bool running;                   // a job we started hasn't been collected yet
static SpCmd runningCmd;
static SpCmd pending;                  // Refresh = no press waiting

// Animations
static constexpr int SLIDE_PX = 18;
static constexpr uint16_t SLIDE_MS = 160;
static constexpr int POP = 307;        // peak scale of a pressed icon, 8.8 (307 = 1.2x)
static Anim textAnim, iconAnim, leftArrow, rightArrow;
static AnimDir skipDir = ANIM_LEFT;    // the way a new track slides in: follows the last skip
static Marquee trackText, artistText;  // names too long for the screen scroll

static uint32_t elapsedMs()
{
  const uint32_t ms = player.progressMs + (player.playing ? millis() - playerAt : 0);
  return min(ms, player.durationMs);
}

static void setElapsed(uint32_t ms)
{
  player.progressMs = ms;
  playerAt = millis();
}

static bool commandBusy() { return pending != SpCmd::Refresh || (running && runningCmd != SpCmd::Refresh); }

// ============================ Talking to Spotify ============================

static bool queue(SpCmd cmd)            // false (and says so) without Wi-Fi
{
  if (!wifiConnected())
  {
    modalShow(NO_WIFI);
    return false;
  }
  pending = cmd;
  return true;
}

static void start(SpCmd cmd)            // tried again at the next check if Spotify is still busy
{
  if (spotifyStart(cmd))
  {
    running = true;
    runningCmd = cmd;
    pending = SpCmd::Refresh;
  }
  animRequestFrameIn(BUSY_CHECK_MS);
}

static void refreshNow() { lastPoll = millis() - POLL_MS; }

// A job we started has finished: take its result.
static void collect(bool ok)
{
  running = false;
  lastPoll = millis();
  if (pending != SpCmd::Refresh)
    return;   // a press is waiting: don't undo what it already shows with older news
  if (!ok)
  {
    if (runningCmd != SpCmd::Refresh)
    {
      modalShow(spotifyJobError());
      soundTone(220, 150);
      refreshNow();                      // undo what the press already showed
    }
    else if (!known)
    {
      failed = true;                     // there's no player to show
      modalShow(spotifyJobError(), true);
    }
    return;
  }
  const SpPlayer &p = spotifyPlayer();
  if (player.track.length() && p.track != player.track)
    textAnim.slideIn(skipDir, SLIDE_PX, SLIDE_MS);
  player = p;
  playerAt = spotifyPlayerAt();
  known = true;
}

// Called every frame while the page is open: collects answers, sends what's waiting, keeps the player fresh.
static void poll()
{
  if (running)
  {
    const SpJob s = spotifyJobState();
    if (s == SpJob::Busy)
    {
      animRequestFrameIn(BUSY_CHECK_MS);
      return;
    }
    collect(s == SpJob::Done);
  }
  if (pending != SpCmd::Refresh)
  {
    start(pending);
    return;
  }
  if (failed)
    return;
  if (!known)
  {
    const char *why = !spotifyConfigured() ? "Spotify not set up. Connect it in the web app."
                      : !wifiConnected()   ? NO_WIFI
                                           : nullptr;
    if (why)
    {
      modalShow(why, true);
      animRequestFrameIn(WAIT_CHECK_MS);   // loads as soon as it can
      return;
    }
    modalClear();
  }
  else if (!wifiConnected())
    return;

  const uint32_t since = millis() - lastPoll;
  const uint32_t every = player.playing && !player.durationMs ? POLL_UNNAMED_MS : POLL_MS;
  const bool trackEnded = player.playing && player.durationMs && elapsedMs() >= player.durationMs;
  if (since >= every || (trackEnded && since >= 1000))
    start(SpCmd::Refresh);
  else
    animRequestFrameIn(every - since);
}

// ============================ Drawing ============================

static constexpr int TRACK_Y = BODY_Y + 2, ARTIST_Y = TRACK_Y + 9;
static constexpr int ICON_W = 12, ICON_X = (SCREEN_W - ICON_W) / 2, ICON_Y = TRACK_Y + 21;   // play / pause
static constexpr int ARROW_W = 6, ARROW_GAP = 13, ARROW_Y = ICON_Y + 1;
static constexpr int TIME_Y = SCREEN_H - FONT_H - 1;
static constexpr int IDLE_DY = BODY_CY - 16 - TRACK_Y;   // "Nothing playing" has no time row: its 32 rows are centred
static constexpr int BAR_H = FONT_H - 1;          // as tall as the digits beside it

static String clock(uint32_t ms)
{
  const unsigned s = ms / 1000;
  char buf[16];
  snprintf(buf, sizeof buf, "%u:%02u", s / 60, s % 60);
  return buf;
}

// Elapsed time, progress bar, length.
static void drawProgress(uint32_t ms)
{
  auto &d = display();
  const String total = clock(player.durationMs);
  const int totalW = textWidth(total.c_str());
  printText(clock(ms).c_str(), 0, TIME_Y);
  printText(total.c_str(), SCREEN_W - totalW, TIME_Y);
  const int x = totalW + 5, w = SCREEN_W - 2 * x;   // clear of the times, however long
  d.drawRoundRect(x, TIME_Y, w, BAR_H, 1, SSD1306_WHITE);
  d.fillRect(x + 2, TIME_Y + 2, (int)((uint64_t)(w - 4) * ms / player.durationMs), BAR_H - 4, SSD1306_WHITE);
}

static void draw()
{
  poll();
  if (!player.active && commandBusy())
    return loaderDraw();
  if (!known)
  {
    if (!modalOpen())                    // hidden behind it, and would redraw non-stop
      loaderDraw();
    return;
  }

  auto &d = display();
  if (!player.active)
  {
    printCentred("Nothing playing", TRACK_Y + IDLE_DY);
    printCentred("OK to resume", ARTIST_Y + IDLE_DY);
    drawIcon(d, ICON_PLAY, ICON_X, ICON_Y + IDLE_DY);
    return;
  }
  marqueeDraw(d, trackText, player.track, 0, TRACK_Y, SCREEN_W, true, &textAnim);
  marqueeDraw(d, artistText, player.artist, 0, ARTIST_Y, SCREEN_W, true, &textAnim);
  drawIconAnim(d, player.playing ? ICON_PAUSE : ICON_PLAY, ICON_X, ICON_Y, iconAnim);
  drawIconAnim(d, ICON_PREV, ICON_X - ARROW_GAP - ARROW_W, ARROW_Y, leftArrow);
  drawIconAnim(d, ICON_NEXT, ICON_X + ICON_W + ARROW_GAP, ARROW_Y, rightArrow);

  if (!player.durationMs)
    return;                              // length not known: no clock or bar
  const uint32_t ms = elapsedMs();
  if (player.playing)
    animRequestFrameIn(1000 - ms % 1000 + 5);   // tick the clock
  drawProgress(ms);
}

// ============================ Page ============================

static void skip(bool next)
{
  if (!queue(next ? SpCmd::Next : SpCmd::Previous))
    return;
  (next ? rightArrow : leftArrow).bump(POP);
  skipDir = next ? ANIM_LEFT : ANIM_RIGHT;
  setElapsed(0);                         // shown straight away; the new name follows from Spotify
}

static void playPause()
{
  if (!queue(player.playing ? SpCmd::Pause : SpCmd::Resume))
    return;
  setElapsed(elapsedMs());
  player.playing = !player.playing;
  iconAnim.bump(POP);
}

static void onButton(Button b)
{
  if (!player.active)
  {
    if (b == BTN_CENTRE && known && !commandBusy())
      queue(SpCmd::Resume);
  }
  else if (b == BTN_LEFT || b == BTN_RIGHT)
    skip(b == BTN_RIGHT);
  else if (b == BTN_CENTRE)
    playPause();
}

static void onEnter()
{
  known = failed = false;
  running = false;                       // an answer still on its way from last time is ignored
  pending = SpCmd::Refresh;
  player = SpPlayer();
  refreshNow();
  marqueeReset(trackText);
  marqueeReset(artistText);
}

const Page spotifyPage = {"Spotify", draw, onButton, onEnter};
