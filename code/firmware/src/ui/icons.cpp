#include <Arduino.h>
#include <math.h>
#include "ui/icons.h"

static constexpr uint16_t W = 1; // white
static constexpr uint16_t K = 0; // black
static constexpr uint16_t X = 2; // invert

// ============================ Menu icons (32 x 32) ============================

static void drawLights(Adafruit_GFX &g, int x, int y, int)  // bulb
{
  g.drawCircle(x + 16, y + 12, 10, W);
  g.drawFastHLine(x + 11, y + 25, 10, W);
  g.fillRect(x + 12, y + 27, 8, 2, W);
  g.fillRect(x + 14, y + 30, 4, 2, W);
  g.drawFastVLine(x + 16, y + 14, 8, W); // filament
}

static void drawHomeAssistant(Adafruit_GFX &g, int x, int y, int)  // house with the HA node tree cut out
{
  // Solid pentagon house: roof from the peak straight into the walls (two triangles: a 2 px peak, symmetric).
  g.fillTriangle(x + 16, y + 1, x + 2, y + 15, x + 30, y + 15, W);
  g.fillTriangle(x + 15, y + 1, x + 2, y + 15, x + 29, y + 15, W);
  g.fillRect(x + 2, y + 15, 29, 17, W);
  // The tree in black: a trunk up the middle with a node on top and a branch to each side.
  g.fillRect(x + 15, y + 9, 2, 23, K);
  g.fillCircle(x + 16, y + 8, 2, K);
  g.fillCircle(x + 9, y + 17, 2, K);
  g.fillCircle(x + 23, y + 13, 2, K);
  for (int d = 0; d < 2; d++)
  {
    g.drawLine(x + 9 + d, y + 17, x + 15 + d, y + 23, K);
    g.drawLine(x + 23 - d, y + 13, x + 16 - d, y + 20, K);
  }
}

static void drawScenes(Adafruit_GFX &g, int x, int y, int)  // four-point sparkle
{
  g.fillTriangle(x + 16, y + 1,  x + 21, y + 16, x + 11, y + 16, W);
  g.fillTriangle(x + 16, y + 31, x + 21, y + 16, x + 11, y + 16, W);
  g.fillTriangle(x + 1,  y + 16, x + 16, y + 11, x + 16, y + 21, W);
  g.fillTriangle(x + 31, y + 16, x + 16, y + 11, x + 16, y + 21, W);
}

static void drawMedia(Adafruit_GFX &g, int x, int y, int)  // play button
{
  g.drawCircle(x + 16, y + 16, 15, W);
  g.fillTriangle(x + 12, y + 9, x + 12, y + 23, x + 24, y + 16, W);
}

static void drawClimate(Adafruit_GFX &g, int x, int y, int)  // thermometer
{
  g.drawRoundRect(x + 12, y + 1, 8, 22, 4, W);
  g.fillCircle(x + 16, y + 25, 6, W);
  g.fillRect(x + 14, y + 10, 4, 14, W);
}

static void drawSettings(Adafruit_GFX &g, int x, int y, int)  // gear
{
  for (int i = 0; i < 8; i++)
  {
    float a = i * (float)M_PI / 4;
    g.fillCircle(x + 16 + (int)roundf(cosf(a) * 12), y + 16 + (int)roundf(sinf(a) * 12), 2, W);
  }
  g.fillCircle(x + 16, y + 16, 10, W);
  g.fillCircle(x + 16, y + 16, 4, K);
}

static void drawBlinds(Adafruit_GFX &g, int x, int y, int)  // window blinds with a pull cord
{
  g.fillRect(x + 2, y + 1, 26, 3, W);
  for (int i = 0; i < 5; i++)
    g.fillRect(x + 4, y + 7 + i * 5, 22, 2, W);
  g.drawFastVLine(x + 29, y + 4, 22, W);
  g.fillCircle(x + 29, y + 27, 2, W);
}

static void drawLocks(Adafruit_GFX &g, int x, int y, int)  // padlock
{
  g.drawRoundRect(x + 9, y + 2, 14, 18, 6, W);
  g.drawRoundRect(x + 10, y + 3, 12, 16, 5, W);
  g.fillRoundRect(x + 5, y + 14, 22, 17, 3, W);
  g.fillCircle(x + 16, y + 21, 3, K);
  g.fillRect(x + 15, y + 22, 3, 6, K);
}

static void drawFans(Adafruit_GFX &g, int x, int y, int)  // three blades in a ring
{
  g.drawCircle(x + 16, y + 16, 15, W);
  for (int i = 0; i < 3; i++)
  {
    float a = -(float)M_PI / 2 + i * 2 * (float)M_PI / 3;
    g.fillCircle(x + 16 + (int)roundf(cosf(a) * 8), y + 16 + (int)roundf(sinf(a) * 8), 4, W);
  }
  g.fillCircle(x + 16, y + 16, 3, W);
}

static void drawCameras(Adafruit_GFX &g, int x, int y, int)  // camera
{
  g.fillRect(x + 10, y + 4, 10, 5, W);
  g.drawRoundRect(x + 1, y + 8, 30, 20, 3, W);
  g.drawCircle(x + 16, y + 18, 7, W);
  g.fillCircle(x + 16, y + 18, 3, W);
}

static void drawPower(Adafruit_GFX &g, int x, int y, int)  // power symbol
{
  g.drawCircle(x + 16, y + 17, 13, W);
  g.drawCircle(x + 16, y + 17, 12, W);
  g.fillRect(x + 11, y + 0, 10, 11, K); // gap in the ring
  g.fillRect(x + 15, y + 1, 3, 15, W);
}

// Spotify logo: a disc with three arcs cut out, widest on top. Each arc is drawn a column at a time;
// its end columns are 1 px thinner.
static void drawSpotifyLogo(Adafruit_GFX &g, int x, int y, int)
{
  static constexpr struct { int top, radius, thick, halfW; } ARCS[] = {{9, 22, 3, 10}, {15, 20, 3, 8}, {21, 18, 2, 6}};
  g.fillCircle(x + 16, y + 16, 15, W);
  for (const auto &a : ARCS)
    for (int dx = -a.halfW; dx <= a.halfW; dx++)
    {
      const int end = abs(dx) == a.halfW ? 1 : 0;
      g.drawFastVLine(x + 16 + dx, y + a.top + (int)roundf(dx * dx / (2.0f * a.radius)) + end, a.thick - end, K);
    }
}

static void drawGames(Adafruit_GFX &g, int x, int y, int)  // gamepad: body, two grips, d-pad and buttons cut out
{
  g.fillRoundRect(x + 1, y + 7, 30, 15, 7, W);
  g.fillCircle(x + 6, y + 21, 5, W);
  g.fillCircle(x + 25, y + 21, 5, W);
  g.fillRect(x + 5, y + 13, 8, 2, K);
  g.fillRect(x + 8, y + 10, 2, 8, K);
  g.fillRect(x + 20, y + 15, 3, 3, K);
  g.fillRect(x + 24, y + 11, 3, 3, K);
}

const Icon ICON_LIGHTS   = makeIcon(32, 32, drawLights);
const Icon ICON_HOME_ASSISTANT = makeIcon(32, 32, drawHomeAssistant);
const Icon ICON_SCENES   = makeIcon(32, 32, drawScenes);
const Icon ICON_MEDIA    = makeIcon(32, 32, drawMedia);
const Icon ICON_CLIMATE  = makeIcon(32, 32, drawClimate);
const Icon ICON_SETTINGS = makeIcon(32, 32, drawSettings);
const Icon ICON_BLINDS   = makeIcon(32, 32, drawBlinds);
const Icon ICON_LOCKS    = makeIcon(32, 32, drawLocks);
const Icon ICON_FANS     = makeIcon(32, 32, drawFans);
const Icon ICON_CAMERAS  = makeIcon(32, 32, drawCameras);
const Icon ICON_POWER    = makeIcon(32, 32, drawPower);
const Icon ICON_SPOTIFY  = makeIcon(32, 32, drawSpotifyLogo);
const Icon ICON_GAMES    = makeIcon(32, 32, drawGames);

// ============================ Playback ============================

static void drawPlay(Adafruit_GFX &g, int x, int y, int)
{
  g.fillTriangle(x + 2, y, x + 2, y + 10, x + 10, y + 5, W);
}

static void drawPause(Adafruit_GFX &g, int x, int y, int)
{
  g.fillRect(x + 2, y, 3, 11, W);
  g.fillRect(x + 7, y, 3, 11, W);
}

// "<" or ">", 2 px thick, ARM + 2 px wide and 2 * ARM + 1 tall.
template <int ARM, bool RIGHT>
static void drawChevron(Adafruit_GFX &g, int x, int y, int)
{
  const int tip = x + (RIGHT ? ARM : 0), open = x + (RIGHT ? 0 : ARM);
  for (int k = 0; k < 2; k++)
  {
    g.drawLine(open + k, y, tip + k, y + ARM, W);
    g.drawLine(tip + k, y + ARM, open + k, y + 2 * ARM, W);
  }
}

const Icon ICON_PLAY     = makeIcon(12, 11, drawPlay);
const Icon ICON_PAUSE    = makeIcon(12, 11, drawPause);
const Icon ICON_PREV     = makeIcon(6, 9, drawChevron<4, false>);
const Icon ICON_NEXT     = makeIcon(6, 9, drawChevron<4, true>);

// ============================ Arrows ============================

const Icon ICON_CHEVRON_LEFT  = makeIcon(7, 11, drawChevron<5, false>);
const Icon ICON_CHEVRON_RIGHT = makeIcon(7, 11, drawChevron<5, true>);

// ============================ List icons (8 x 8 bitmaps) ============================

static const uint8_t SM_WIFI[] = {0x00, 0x3C, 0x42, 0x99, 0x24, 0x08, 0x00, 0x00};
static const uint8_t SM_INFO[] = {0x30, 0x30, 0x00, 0x30, 0x30, 0x30, 0x30, 0x30};
static const uint8_t SM_SNAKE[] = {0x00, 0x07, 0x77, 0x54, 0x54, 0x54, 0xDC, 0x00};
static const uint8_t SM_BIRD[] = {0x00, 0x3C, 0x7A, 0xFE, 0x8F, 0x7C, 0x38, 0x00};

const Icon ICON_SM_WIFI = makeBitmapIcon(8, 8, SM_WIFI);
const Icon ICON_SM_INFO = makeBitmapIcon(8, 8, SM_INFO);
const Icon ICON_SM_SNAKE = makeBitmapIcon(8, 8, SM_SNAKE);
const Icon ICON_SM_BIRD = makeBitmapIcon(8, 8, SM_BIRD);

// ============================ Header ============================

// Back marker: 2 px stroke "<", 5 x 7.
static const uint8_t BACK[] = {0x18, 0x30, 0x60, 0xC0, 0x60, 0x30, 0x18};
const Icon ICON_BACK = makeBitmapIcon(5, 7, BACK);

// ============================ Status icons ============================

// Four bars of rising height. Missing bars are dots; 0 bars adds a slash.
static void drawWifi(Adafruit_GFX &g, int x, int y, int bars)
{
  for (int i = 0; i < 4; i++)
  {
    int h = 2 + i * 2, bx = x + i * 3;
    if (i < bars)
      g.fillRect(bx, y + 8 - h, 2, h, W);
    else
      g.drawPixel(bx, y + 7, W);
  }
  if (bars <= 0)
    g.drawLine(x, y + 7, x + 10, y, W);
}

// Outline, fill by percent, nub on the right.
static void drawBatteryBody(Adafruit_GFX &g, int x, int y, int pct)
{
  g.drawRect(x, y, 13, 7, W);
  g.fillRect(x + 13, y + 2, 2, 3, W);
  int w = constrain(pct, 0, 100) * 9 / 100;
  if (w > 0)
    g.fillRect(x + 2, y + 2, w, 3, W);
}

static void drawBatteryCharging(Adafruit_GFX &g, int x, int y, int pct)
{
  drawBatteryBody(g, x, y, pct);
  g.drawFastVLine(x + 6, y + 1, 5, X);
}

const Icon ICON_WIFI             = makeIcon(11, 8, drawWifi);
const Icon ICON_BATTERY          = makeIcon(15, 7, drawBatteryBody);
const Icon ICON_BATTERY_CHARGING = makeIcon(15, 7, drawBatteryCharging);

// ============================ Engine ============================

void drawIcon(Adafruit_GFX &g, const Icon &icon, int x, int y, int value)
{
  if (icon.draw)
    icon.draw(g, x, y, value);
  else if (icon.bitmap)
    g.drawBitmap(x, y, icon.bitmap, icon.w, icon.h, 1);
}
