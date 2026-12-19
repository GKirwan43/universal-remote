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

static void drawMusic(Adafruit_GFX &g, int x, int y, int)  // two eighth notes joined by a beam
{
  g.fillCircle(x + 9, y + 25, 5, W);
  g.fillRect(x + 13, y + 5, 2, 20, W);
  g.fillCircle(x + 24, y + 21, 5, W);
  g.fillRect(x + 28, y + 2, 2, 19, W);
  for (int d = 0; d < 5; d++)
    g.drawLine(x + 13, y + 5 + d, x + 29, y + 2 + d, W);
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
const Icon ICON_MUSIC    = makeIcon(32, 32, drawMusic);

// ============================ Playback ============================

static void drawSmPlay(Adafruit_GFX &g, int x, int y, int) { g.fillTriangle(x, y, x, y + 6, x + 3, y + 3, W); }

static void drawSmPause(Adafruit_GFX &g, int x, int y, int)
{
  g.fillRect(x, y, 2, 7, W);
  g.fillRect(x + 3, y, 2, 7, W);
}

static void drawPlay(Adafruit_GFX &g, int x, int y, int)   // two triangles: a 2 px tip, symmetric
{
  g.fillTriangle(x + 2, y, x + 2, y + 13, x + 12, y + 6, W);
  g.fillTriangle(x + 2, y, x + 2, y + 13, x + 12, y + 7, W);
}

static void drawPause(Adafruit_GFX &g, int x, int y, int)
{
  g.fillRect(x + 2, y, 4, 14, W);
  g.fillRect(x + 8, y, 4, 14, W);
}

const Icon ICON_SM_PLAY  = makeIcon(4, 7, drawSmPlay);
const Icon ICON_SM_PAUSE = makeIcon(5, 7, drawSmPause);
const Icon ICON_PLAY     = makeIcon(14, 14, drawPlay);
const Icon ICON_PAUSE    = makeIcon(14, 14, drawPause);

// ============================ Arrows ============================

// 2 px thick chevrons, 7 x 11.
static void drawChevronLeft(Adafruit_GFX &g, int x, int y, int)
{
  for (int k = 0; k < 2; k++)
  {
    g.drawLine(x + 5 + k, y, x + k, y + 5, W);
    g.drawLine(x + k, y + 5, x + 5 + k, y + 10, W);
  }
}

static void drawChevronRight(Adafruit_GFX &g, int x, int y, int)
{
  for (int k = 0; k < 2; k++)
  {
    g.drawLine(x + k, y, x + 5 + k, y + 5, W);
    g.drawLine(x + 5 + k, y + 5, x + k, y + 10, W);
  }
}

const Icon ICON_CHEVRON_LEFT  = makeIcon(7, 11, drawChevronLeft);
const Icon ICON_CHEVRON_RIGHT = makeIcon(7, 11, drawChevronRight);

// ============================ List icons (8 x 8 bitmaps) ============================

static const uint8_t SM_WIFI[] = {0x00, 0x3C, 0x42, 0x99, 0x24, 0x08, 0x00, 0x00};
static const uint8_t SM_INFO[] = {0x30, 0x30, 0x00, 0x30, 0x30, 0x30, 0x30, 0x30};

const Icon ICON_SM_WIFI = makeBitmapIcon(8, 8, SM_WIFI);
const Icon ICON_SM_INFO = makeBitmapIcon(8, 8, SM_INFO);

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
