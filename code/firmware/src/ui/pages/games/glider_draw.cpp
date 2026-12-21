#include "ui/pages/games/glider_draw.h"
#include "ui/pages/games/space_sprites.h"
#include "ui/pages/games/game_screens.h"
#include "ui/header.h"
#include "ui/layout.h"
#include "ui/text.h"
#include "drivers/display.h"
#include <Arduino.h>

using Game = GliderGame;
using namespace sprites;
static constexpr uint16_t W = SSD1306_WHITE, X = SSD1306_BLACK;

// 5 x 5 pictures, one byte per row, centred on (x, y).
static constexpr uint8_t COIN[]       = {0x70, 0x88, 0x88, 0x88, 0x70};
static constexpr uint8_t COIN_EDGE[]  = {0x20, 0x50, 0x50, 0x50, 0x20};   // turned half away
static constexpr uint8_t SHIELD[]     = {0xF8, 0x88, 0x88, 0x50, 0x20};
static constexpr uint8_t BOLT[]       = {0x30, 0x60, 0xF8, 0x30, 0x60};
static constexpr uint8_t REPEL[]      = {0xA8, 0x00, 0xA8, 0x00, 0xA8};
static constexpr const uint8_t *POWER_UPS[] = {SHIELD, BOLT, REPEL, HEART};   // in the order of Effect

// ============================ World ============================

// Two walls, with a sparse pattern outside them that moves with the world.
static void drawWalls(const Game &g)
{
  static constexpr int EVERY = 4;                 // columns between places that are worked out
  auto &d = display();
  const int worldX = px(g.x), worldY = px(g.y);
  float top, bottom;
  g.track.walls(g.x - Game::BEHIND, top, bottom);
  int t0 = sy(top), b0 = sy(bottom);
  for (int x0 = 0; x0 < SCREEN_W; x0 += EVERY)
  {
    g.track.walls(g.x + (x0 + EVERY - Game::SHIP_PX) * space::UNITS, top, bottom);
    const int t1 = sy(top), b1 = sy(bottom);
    d.drawLine(x0, t0, x0 + EVERY, t1, W);
    d.drawLine(x0, t0 - 1, x0 + EVERY, t1 - 1, W);
    d.drawLine(x0, b0, x0 + EVERY, b1, W);
    d.drawLine(x0, b0 + 1, x0 + EVERY, b1 + 1, W);

    // One dot in every 4 x 4 pixels, every other column of them half a step lower.
    const int x = x0 + (-(worldX + x0) & (EVERY - 1)), shift = ((worldX + x) & 4) / 2;
    const int first = BODY_Y + (-(worldY + BODY_Y + shift) & 3);
    for (int y = first; y < SCREEN_H; y += 4)
      if (y < min(t0, t1) - 2 || y > max(b0, b1) + 2)
        d.drawPixel(x, y, W);
    t0 = t1;
    b0 = b1;
  }
}

static void drawPad(const Game &g)
{
  static constexpr int CHEVRONS = 3, APART = 6, ARM = 4;
  if (!g.pad.on || offScreen(sx(g.pad.x), Game::BOOST_HALF_LENGTH / space::UNITS + ARM))
    return;
  const int lit = (int)(g.time * 8) % (CHEVRONS + 1);   // they light up one after the other
  for (int i = 0; i < CHEVRONS; i++)
  {
    const float at = g.pad.x + (i - 1) * APART * space::UNITS;
    const int x = sx(at), y = sy(g.padY(at));
    for (int k = 0; k <= (i == lit ? 1 : 0); k++)
    {
      display().drawLine(x + k - ARM / 2, y - ARM, x + k + ARM / 2, y, W);
      display().drawLine(x + k + ARM / 2, y, x + k - ARM / 2, y + ARM, W);
    }
  }
}

// A dotted edge, with frost inside.
static void drawIce(const Game &g)
{
  const int x = sx(g.ice.x), y = sy(g.ice.y), r = px(g.ice.r);
  if (!g.ice.on || offScreen(x, r))
    return;
  auto &d = display();
  for (int j = -r; j <= r; j++)
    for (int i = -r; i <= r; i++)
    {
      const int d2 = i * i + j * j;
      const bool edge = d2 > (r - 1) * (r - 1) && d2 <= r * r;
      if ((edge && ((i + j) & 1)) || (d2 < (r - 1) * (r - 1) && (i + 2 * j) % 5 == 0))
        d.drawPixel(x + i, y + j, W);
    }
}

static void drawPickups(const Game &g)
{
  const bool edgeOn = ((int)(g.time * 4) & 3) == 3;     // the coins turn
  for (int i = 0; i < Game::COINS; i++)
    if (g.coinLine.on & (1 << i))
      picture(edgeOn ? COIN_EDGE : COIN, sx(g.coinLine.x[i]), sy(g.coinLine.y[i]));

  const int x = sx(g.powerUp.x), y = sy(g.powerUp.y) + ((int)(g.time * 3) & 1);   // it bobs
  if (!g.powerUp.on || offScreen(x, 5))
    return;
  display().fillRoundRect(x - 4, y - 4, 9, 9, 2, W);
  picture(POWER_UPS[(int)g.powerUp.kind], x, y, X);
}

static void drawBodies(const Game &g)
{
  auto &d = display();
  for (int i = 0; i < g.bodyCount; i++)
  {
    const GliderBody &b = g.bodies[i];
    const int x = sx(b.x), y = sy(b.y), r = px(b.r);
    if ((b.planet && !b.planet->hitsLeft) || offScreen(x, r + 4))
      continue;
    if (!b.planet)                                // a sun: a disc with rays that flicker
    {
      d.fillCircle(x, y, r, W);
      const int in = r + 2, out = r + 3 + ((int)(g.time * 4) & 1), din = in * 7 / 10, dout = out * 7 / 10;
      for (int s = -1; s <= 1; s += 2)
      {
        d.drawLine(x + s * in, y, x + s * out, y, W);
        d.drawLine(x, y + s * in, x, y + s * out, W);
        d.drawLine(x + s * din, y + s * din, x + s * dout, y + s * dout, W);
        d.drawLine(x + s * din, y - s * din, x + s * dout, y - s * dout, W);
      }
      continue;
    }
    d.fillCircle(x, y, r, b.planet->flash > 0 ? W : X);
    d.drawCircle(x, y, r, W);
    d.drawLine(x - r - 2, y + 1, x + r + 2, y - 1, W);  // its ring
  }
}

// ============================ Ships ============================

static void drawShip(const Game &g)
{
  auto &d = display();
  const int x = Game::SHIP_PX, y = MID_Y, blink = (int)(g.time * 14) & 1;
  if (g.on(Effect::Saved) && blink)               // can't be hurt
    return;
  drawDart(x, y, g.angle, true);

  const int flame = (g.on(Effect::Boost) ? 9 : 2) + 2 * blink;
  const float c = cosf(g.angle), s = sinf(g.angle);
  d.drawLine(x - lroundf(3 * c), y - lroundf(3 * s), x - lroundf((3 + flame) * c), y - lroundf((3 + flame) * s), W);

  // These blink when they are about to run out.
  if (g.on(Effect::Shield) && (g.fraction(Effect::Shield) > 0.2f || blink))
    d.drawCircle(x, y, 7, W);
  if (g.on(Effect::Repel) && (g.fraction(Effect::Repel) > 0.2f || blink))
    for (int i = 0; i < 16; i++)
    {
      const float a = i * (float)TWO_PI / 16 + g.time;
      d.drawPixel(x + lroundf(cosf(a) * Game::REPEL_R / space::UNITS), y + lroundf(sinf(a) * Game::REPEL_R / space::UNITS), W);
    }
}

static void drawRaider(const Game &g)
{
  const GliderRaider &r = g.raider;
  if (!r.on)
    return;
  const int y = MID_Y + px(r.oy);
  if (r.seen)
    drawDart(Game::SHIP_PX + px(r.ox), y, r.heading, false);
  else if ((int)(g.time * 6) & 1)                 // on its way: a warning at the edge it will come from
    printText("!", SCREEN_W - FONT_W, constrain(y - FONT_H / 2, BODY_Y, SCREEN_H - FONT_H));
}

static void drawBullets(const Game &g)
{
  for (const SpaceBullet &s : g.shots)
    drawShot(s, g.vx, g.vy);
  for (const SpaceBullet &b : g.bullets)
    drawBullet(b);
}

// ============================ The whole picture ============================

void gliderDrawField(const Game &g, bool shipAlive)
{
  setCamera(g.x, g.y, Game::SHIP_PX);
  drawWalls(g);
  drawPad(g);
  drawIce(g);
  drawBodies(g);
  drawPickups(g);
  for (const SpaceRock &r : g.rocks)
    drawRock(r);
  drawRaider(g);
  drawBullets(g);
  if (shipAlive)
    drawShip(g);
  drawDebris(g.debris);
}

static const char *const EFFECT_NAMES[] = {"SHIELD", "RAPID FIRE", "REPEL", "EXTRA LIFE", "BOOST", "MORE AMMO", "GUN FROZEN", "SAVED!"};
static_assert(sizeof(EFFECT_NAMES) / sizeof(EFFECT_NAMES[0]) == (int)Effect::Count, "one per effect");

static void drawAmmo(const Game &g)
{
  static constexpr int X0 = HEADER_TEXT_X, AMMO_W = 20, TIER_W = 2, H = 4;
  auto &d = display();
  const int w = AMMO_W + TIER_W * g.ammoTier;
  const float level = g.on(Effect::Rapid) ? 1 : g.ammo / g.ammoCap();   // rapid fire doesn't use any
  d.drawRect(X0, ROW1_Y, w, H, W);
  if (g.on(Effect::Freeze))
    d.drawLine(X0, ROW1_Y + H - 1, X0 + w - 1, ROW1_Y, W);              // crossed out
  else
    d.fillRect(X0 + 1, ROW1_Y + 1, lroundf((w - 2) * level), H - 2, W);
}

static void drawCoinCount(const Game &g)
{
  picture(COIN, HEADER_TEXT_X + 2, ROW2_Y + 2);
  gameTinyDraw(g.coinsNeeded() ? String(g.coins) + "/" + String(g.coinsNeeded()) : String("MAX"), HEADER_TEXT_X + 7, ROW2_Y);
}

static void drawEffect(const Game &g)
{
  const Effect e = g.latestEffect();
  if (e == Effect::None)
    return;
  const String name(EFFECT_NAMES[(int)e]);
  const int w = gameTinyWidth(name), x = (SCREEN_W - w) / 2;
  gameTinyDraw(name, x, 4);
  display().drawFastHLine(x, 11, lroundf(w * g.fraction(e)), W);
}

static void drawScore(const Game &g)
{
  drawScoreAndCombo(g.score(), g.combo ? g.multiplier() : 0, g.comboLeft / Game::COMBO_S);
  if (g.extraLife)
    picture(HEART, COMBO_END - 7, ROW2_Y + 2);
}

void gliderDrawHud(const Game &g)
{
  gameHeaderClear();
  drawAmmo(g);
  drawCoinCount(g);
  drawEffect(g);
  drawScore(g);
}
