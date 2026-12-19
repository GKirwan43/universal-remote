#include "ui/pages/spotify_page.h"
#include "ui/widgets/loader.h"
#include "ui/widgets/message.h"
#include "ui/widgets/marquee.h"
#include "ui/layout.h"
#include "ui/ui.h"
#include "ui/anim/anim.h"
#include "drivers/display.h"
#include "drivers/sound.h"
#include "net/spotify_client.h"
#include "net/wifi_mgr.h"
#include <vector>

// Both pages share one view of Spotify: the playlists, the last player state read, and the
// request queue. Spotify is asked one thing at a time (see net/spotify_client); a button press
// while it's busy waits as `pending` (the latest press wins) and goes as soon as it's free.

static constexpr uint32_t POLL_MS = 5000;        // re-read the player this often while a page is open
static constexpr uint32_t BUSY_CHECK_MS = 100;   // while waiting on Spotify

static const char *const NOT_SET_UP = "Spotify not set up. Connect it in the web app.";

static bool configured;                // checked on entry and on each press (not per frame: NVS read)
static bool loading;                   // first load: loader instead of the list
static bool loaded;                    // playlists have arrived at least once
static String message;                 // shown instead of the page (error)
static std::vector<SpPlaylist> playlists;
static SpPlayer player;                // last read, adjusted locally right after a press
static uint32_t playerAt;              // millis() that `player` is from
static uint32_t lastPoll;

static bool running;                   // a job we started hasn't been collected yet
static SpCmd runningCmd;
static bool hasPending;
static SpCmd pendingCmd;
static String pendingUri;

// Now Playing animations (also started by the shared code when a new track arrives)
static constexpr int SLIDE_PX = 18;
static constexpr uint16_t SLIDE_MS = 160;
static constexpr int ARROW_GAP = 15;
static constexpr int ARROW_POP = 307;
static Anim textAnim, iconAnim, leftArrow, rightArrow;
static int8_t skipDir = 1;             // direction of the last skip: new track slides in from it
static Marquee stripText, trackText, artistText;   // names too long for the screen scroll

// ============================ Shared ============================

static uint32_t elapsedMs()
{
  const uint32_t ms = player.progressMs + (player.playing ? millis() - playerAt : 0);
  return min(ms, player.durationMs);
}

static void queue(SpCmd cmd, const String &uri = "")
{
  if (!wifiConnected())
  {
    message = "No Wi-Fi.";
    return;
  }
  hasPending = true;
  pendingCmd = cmd;
  pendingUri = uri;
}

static void resetList();

static void load()
{
  message = "";
  if (!configured)
    return;
  hasPending = false;
  queue(SpCmd::LoadPlaylists);
  loading = message.isEmpty();
}

static bool isCommand(SpCmd c) { return c != SpCmd::Refresh && c != SpCmd::LoadPlaylists; }

// A job we started has finished: take its result.
static void collect(SpJob s)
{
  running = false;
  lastPoll = millis();
  if (s == SpJob::Failed)
  {
    if (runningCmd == SpCmd::Refresh && !hasPending)
      Serial.printf("Spotify refresh failed: %s\n", spotifyJobError().c_str());   // keep the last state
    else
    {
      message = spotifyJobError();
      if (isCommand(runningCmd))
        soundTone(220, 150);
    }
    if (runningCmd == SpCmd::LoadPlaylists)
      loading = false;
    return;
  }
  if (runningCmd == SpCmd::LoadPlaylists)
  {
    playlists = spotifyPlaylists();
    loading = false;
    loaded = true;
    resetList();
  }
  if (runningCmd == SpCmd::Play)
    soundTone(1760, 40);
  if (hasPending && !isCommand(runningCmd))
    return;   // a press is waiting: don't undo what it already shows with older news
  const SpPlayer &p = spotifyPlayer();
  if (player.track.length() && p.track != player.track)
    textAnim.slideIn(skipDir < 0 ? ANIM_RIGHT : ANIM_LEFT, SLIDE_PX, SLIDE_MS);
  player = p;
  playerAt = spotifyPlayerAt();
}

// Called every frame by both pages: collects answers, sends what's waiting, keeps the player fresh.
static void poll()
{
  if (!configured)
    return;
  if (running)
  {
    const SpJob s = spotifyJobState();
    if (s == SpJob::Busy)
    {
      animRequestFrameIn(BUSY_CHECK_MS);
      return;
    }
    collect(s);
  }
  if (hasPending)
  {
    if (spotifyStart(pendingCmd, pendingUri))
    {
      running = true;
      runningCmd = pendingCmd;
      hasPending = false;
    }
    animRequestFrameIn(BUSY_CHECK_MS);
    return;
  }
  if (message.length() || !wifiConnected())
    return;
  const uint32_t since = millis() - lastPoll;
  const bool trackEnded = player.playing && player.durationMs && elapsedMs() >= player.durationMs;
  if (since >= POLL_MS || (trackEnded && since >= 1000))
  {
    if (spotifyStart(SpCmd::Refresh))
    {
      running = true;
      runningCmd = SpCmd::Refresh;
    }
    animRequestFrameIn(BUSY_CHECK_MS);
  }
  else
    animRequestFrameIn(POLL_MS - since);
}

// Shorten text to fit maxW pixels, ending in "." like the header does.
static String fitText(const String &s, int maxW)
{
  const int maxChars = (maxW + 1) / FONT_W;
  if ((int)s.length() <= maxChars)
    return s;
  return s.substring(0, max(0, maxChars - 1)) + ".";
}

// The list's selection bar: invert a block, then knock out its four corner pixels.
// A template because getPixel() isn't part of Adafruit_GFX (canvas and display each have one).
template <typename G>
static void invertBar(G &g, int y, int h, int w)
{
  for (int yy = max(0, y); yy < min((int)g.height(), y + h); yy++)
    for (int xx = 0; xx < w; xx++)
      g.drawPixel(xx, yy, !(g.getPixel(xx, yy)));
  g.drawPixel(0, y, 0);
  g.drawPixel(w - 1, y, 0);
  g.drawPixel(0, y + h - 1, 0);
  g.drawPixel(w - 1, y + h - 1, 0);
}

// ============================ Spotify (list + strip) ============================

// Same look as ui/widgets/list, with 3 rows so the strip fits underneath.
static constexpr int ROW_H = 12, ROWS = 3, BROWSE_H = ROWS * ROW_H;
static constexpr int LIST_W = SCREEN_W - 3, TEXT_X = 6, TEXT_DY = (ROW_H - FONT_H) / 2;
static constexpr int RULE_Y = BODY_Y + BROWSE_H, STRIP_Y = RULE_Y + 1, STRIP_H = SCREEN_H - STRIP_Y;
static constexpr int STRIP_TEXT_X = 9;
static constexpr uint16_t MOVE_MS = 150;

static int sel, top;                   // sel == playlists.size() means the strip
static Tween barY, scrollY;

static GFXcanvas1 &canvas()
{
  static GFXcanvas1 c(SCREEN_W, BROWSE_H);
  return c;
}

static int count() { return (int)playlists.size(); }

static void resetList()
{
  sel = top = 0;
  barY.set(0);
  scrollY.set(0);
}

static void moveTo()
{
  if (sel >= count())
    return;
  if (sel < top)
    top = sel;
  else if (sel >= top + ROWS)
    top = sel - ROWS + 1;
  barY.run(barY.value(), sel * ROW_H, MOVE_MS, easeOut);
  scrollY.run(scrollY.value(), top * ROW_H, MOVE_MS, easeOut);
}

static void drawBrowser()
{
  if (barY.active() || scrollY.active())
    animRequestFrame();
  const int scroll = scrollY.value(), n = count();
  GFXcanvas1 &c = canvas();
  c.fillScreen(0);
  c.setTextSize(1);
  c.setTextColor(1);
  c.setTextWrap(false);
  if (n == 0)
  {
    c.setCursor(TEXT_X, TEXT_DY);
    c.print("No playlists");
  }
  const int first = scroll / ROW_H;
  for (int i = first; i < n && i <= first + ROWS; i++)
  {
    const SpPlaylist &p = playlists[i];
    const int y = i * ROW_H - scroll;
    int nameW = LIST_W - 3 - TEXT_X;
    if (p.tracks >= 0)
    {
      const String tracks(p.tracks);
      const int cx = LIST_W - 3 - textWidth(tracks.c_str());
      c.setCursor(cx, y + TEXT_DY);
      c.print(tracks);
      nameW = cx - 6 - TEXT_X;
    }
    c.setCursor(TEXT_X, y + TEXT_DY);
    c.print(fitText(p.name, nameW));
  }
  if (sel < n)
    invertBar(c, barY.value() - scroll, ROW_H, LIST_W);
  if (n > ROWS)
  {
    const int thumbH = max(4, BROWSE_H * ROWS / n);
    c.drawFastVLine(SCREEN_W - 1, (BROWSE_H - thumbH) * scroll / ((n - ROWS) * ROW_H), thumbH, 1);
  }
  auto &d = display();
  d.drawBitmap(0, BODY_Y, c.getBuffer(), SCREEN_W, BROWSE_H, SSD1306_WHITE);

  d.drawFastHLine(0, RULE_Y, SCREEN_W, SSD1306_WHITE);
  d.setTextSize(1);
  d.setTextColor(SSD1306_WHITE);
  d.setTextWrap(false);
  d.setCursor(STRIP_TEXT_X, STRIP_Y + 2);
  if (player.active)
  {
    drawIcon(d, player.playing ? ICON_SM_PLAY : ICON_SM_PAUSE, 2, STRIP_Y + 2);
    marqueeDraw(d, stripText, player.track + " - " + player.artist, STRIP_TEXT_X, STRIP_Y + 2,
                LIST_W - STRIP_TEXT_X - 2);
  }
  else
    d.print("Nothing playing");
  if (sel == n)
    invertBar(d, STRIP_Y, STRIP_H, LIST_W);
}

static void drawSpotify()
{
  poll();
  if (!configured)
    messageDraw(NOT_SET_UP);
  else if (message.length())
    messageDraw(message);
  else if (loading)
    loaderDraw("Loading...");
  else
    drawBrowser();
}

static void spotifyButton(Button b)
{
  if (!configured)
  {
    configured = spotifyConfigured();    // may have been set up on the website meanwhile
    if (configured)
      load();
    return;
  }
  if (message.length())                  // Centre retries, anything else just dismisses
  {
    if (b == BTN_CENTRE || !loaded)
      load();
    else
      message = "";
    return;
  }
  if (loading)
    return;
  const int n = count();
  if (b == BTN_UP && sel > 0)
  {
    sel--;
    moveTo();
  }
  else if (b == BTN_DOWN && sel < n)
  {
    sel++;
    moveTo();
  }
  else if (b == BTN_CENTRE)
  {
    if (sel == n)
      uiPush(&nowPlayingPage);
    else
      queue(SpCmd::Play, playlists[sel].uri);
  }
}

static void spotifyEnter()
{
  configured = spotifyConfigured();
  loaded = false;
  playlists.clear();
  resetList();
  marqueeReset(stripText);
  load();
}

const Page spotifyPage = {"Spotify", drawSpotify, spotifyButton, spotifyEnter};

// ============================ Now Playing ============================

static constexpr int BIG = 14, ICON_X = (SCREEN_W - BIG) / 2, ICON_Y = BODY_Y + 22;
static constexpr int ARROW_Y = ICON_Y + (BIG - 11) / 2;
static constexpr int LEFT_X = ICON_X - ARROW_GAP - 7, RIGHT_X = ICON_X + BIG + ARROW_GAP;
static constexpr int TIME_Y = SCREEN_H - FONT_H;

static String clock(uint32_t ms)
{
  const uint32_t s = ms / 1000;
  char buf[12];
  snprintf(buf, sizeof buf, "%lu:%02lu", (unsigned long)(s / 60), (unsigned long)(s % 60));
  return buf;
}

static void drawNowPlaying()
{
  poll();
  if (message.length())
    return messageDraw(message);
  if (!player.active)
    return messageDraw("Nothing playing. Pick a playlist.");

  auto &d = display();
  const uint32_t ms = elapsedMs();
  if (player.playing)
    animRequestFrameIn(1000 - ms % 1000 + 5);   // tick the clock
  marqueeDraw(d, trackText, player.track, 0, BODY_Y + 3, SCREEN_W, true, &textAnim);
  marqueeDraw(d, artistText, player.artist, 0, BODY_Y + 12, SCREEN_W, true, &textAnim);
  drawIconAnim(d, player.playing ? ICON_PAUSE : ICON_PLAY, ICON_X, ICON_Y, iconAnim);
  drawIconAnim(d, ICON_CHEVRON_LEFT, LEFT_X, ARROW_Y, leftArrow);
  drawIconAnim(d, ICON_CHEVRON_RIGHT, RIGHT_X, ARROW_Y, rightArrow);

  const String el = clock(ms), total = clock(player.durationMs);
  d.setTextSize(1);
  d.setTextColor(SSD1306_WHITE);
  d.setTextWrap(false);
  d.setCursor(0, TIME_Y);
  d.print(el);
  d.setCursor(SCREEN_W - textWidth(total.c_str()), TIME_Y);
  d.print(total);
  const int barX = textWidth("0:00") + 5, barW = SCREEN_W - 2 * barX;
  for (int x = 0; x < barW; x += 2)
    d.drawPixel(barX + x, TIME_Y + 3, SSD1306_WHITE);
  if (player.durationMs)
    d.fillRect(barX, TIME_Y + 2, (int)((uint64_t)barW * ms / player.durationMs), 3, SSD1306_WHITE);
}

static void nowPlayingButton(Button b)
{
  if (message.length())
  {
    message = "";
    return;
  }
  if (!player.active)
    return;
  switch (b)
  {
    case BTN_LEFT:
    case BTN_RIGHT:
    {
      const bool next = b == BTN_RIGHT;
      queue(next ? SpCmd::Next : SpCmd::Previous);
      (next ? rightArrow : leftArrow).bump(ARROW_POP);
      skipDir = next ? 1 : -1;
      player.progressMs = 0;              // shown straight away; the new name follows from Spotify
      playerAt = millis();
      break;
    }
    case BTN_CENTRE:
      queue(player.playing ? SpCmd::Pause : SpCmd::Resume);
      player.progressMs = elapsedMs();
      playerAt = millis();
      player.playing = !player.playing;
      iconAnim.bump();
      break;
    default:
      break;
  }
}

static void nowPlayingEnter()
{
  lastPoll = millis() - POLL_MS;       // read the player straight away
  marqueeReset(trackText);
  marqueeReset(artistText);
}

const Page nowPlayingPage = {"Now Playing", drawNowPlaying, nowPlayingButton, nowPlayingEnter};
