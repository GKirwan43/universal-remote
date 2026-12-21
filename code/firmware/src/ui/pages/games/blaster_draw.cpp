#include "ui/pages/games/blaster_draw.h"
#include "ui/pages/games/space_sprites.h"
#include "ui/pages/games/game_screens.h"
#include "ui/header.h"
#include "ui/layout.h"
#include "ui/text.h"
#include "drivers/display.h"
#include <Arduino.h>

using namespace sprites;

static constexpr uint16_t W = SSD1306_WHITE, X = SSD1306_BLACK;

// A cube seen from the side it is turned to: the three faces in view.
static void drawBox(const BlasterBox &b)
{
  static constexpr float SIDE = 0.8f;               // of its size, so that its corners don't stick out too far
  const float half = b.size * b.scale() * SIDE / space::UNITS;
  if (half < 0.5f)
    return;
  auto &d = display();
  const float ct = cosf(b.turn), st = sinf(b.turn), ci = cosf(b.tilt), si = sinf(b.tilt);
  // Where its three axes point, on the screen and towards the viewer.
  float axis[3][3] = {{ct, st * si, st * ci}, {0, ci, -si}, {-st, ct * si, ct * ci}};
  for (auto &a : axis)
    if (a[2] < 0)
      for (float &v : a)
        v = -v;

  const float midX = sx(b.x), midY = sy(b.y);
  for (int f = 0; f < 3; f++)
  {
    const float *n = axis[f], *u = axis[(f + 1) % 3], *v = axis[(f + 2) % 3];
    int cx[4], cy[4];
    for (int i = 0; i < 4; i++)
    {
      const int su = i == 0 || i == 3 ? -1 : 1, sv = i < 2 ? -1 : 1;
      cx[i] = lroundf(midX + half * (n[0] + su * u[0] + sv * v[0]));
      cy[i] = lroundf(midY + half * (n[1] + su * u[1] + sv * v[1]));
    }
    const uint16_t fill = b.kick > 0.5f ? W : X;    // lights up when hit
    d.fillTriangle(cx[0], cy[0], cx[1], cy[1], cx[2], cy[2], fill);
    d.fillTriangle(cx[0], cy[0], cx[2], cy[2], cx[3], cy[3], fill);
    for (int i = 0; i < 4; i++)
      d.drawLine(cx[i], cy[i], cx[(i + 1) % 4], cy[(i + 1) % 4], W);
  }
}

// Four corners around what the gun is aimed at.
static void drawTarget(const BlasterGame &g)
{
  static constexpr int ARM = 2;
  if (!g.target.on)
    return;
  const int x = sx(g.target.x), y = sy(g.target.y), r = px(g.target.r) + 3;
  for (int i = -1; i <= 1; i += 2)
    for (int j = -1; j <= 1; j += 2)
    {
      display().drawLine(x + i * r, y + j * r, x + i * (r - ARM), y + j * r, W);
      display().drawLine(x + i * r, y + j * r, x + i * r, y + j * (r - ARM), W);
    }
}

void blasterDrawField(const BlasterGame &g)
{
  setCamera(0, BlasterGame::H / 2, 0);   // it stands still: the whole field is in view
  for (const BlasterBox &b : g.boxes)
    drawBox(b);
  for (const SpaceRock &r : g.rocks)
    drawRock(r);
  for (const BlasterEnemy &e : g.enemies)
    if (e.hitsLeft)
      drawDart(sx(e.x), sy(e.y), e.angle, false);
  for (const SpaceBullet &s : g.shots)
    drawShot(s, 0, 0);
  for (const SpaceBullet &b : g.bullets)
    drawBullet(b);
  if (g.lives && !(g.safe > 0 && ((int)(g.time * 14) & 1)))   // blinks while nothing can hurt it
    drawDart(sx(g.x), sy(g.y), g.angle, true);
  drawTarget(g);
  drawDebris(g.debris);
  if (g.sinceFlash < BlasterGame::FLASH_S)
    display().fillRect(0, BODY_Y, SCREEN_W, BODY_H, SSD1306_INVERSE);
}

void blasterDrawHud(const BlasterGame &g)
{
  gameHeaderClear();
  for (int i = 0; i < g.lives; i++)
    picture(HEART, HEADER_TEXT_X + 3 + i * 7, HEADER_H / 2 - 1);
  printCentred(String((int)ceilf(g.timeLeft)).c_str(), (HEADER_H - FONT_H) / 2);
  drawScoreAndCombo(g.score, g.combo ? g.multiplier() : 0, g.comboLeft / BlasterGame::COMBO_S);
}
