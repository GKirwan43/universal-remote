#include "ui/pages/games/space_sprites.h"
#include "ui/pages/games/game_screens.h"
#include "ui/layout.h"
#include "drivers/display.h"
#include <Arduino.h>

static_assert(space::FIELD_W == SCREEN_W && space::FIELD_H == BODY_H, "the field must fill the page body");

static constexpr uint16_t W = SSD1306_WHITE, X = SSD1306_BLACK;

namespace sprites
{

static float camX, camY;
static int camScreenX;
void setCamera(float x, float y, int screenX)
{
  camX = x;
  camY = y;
  camScreenX = screenX;
}
int px(float units) { return (int)lroundf(units / space::UNITS); }
int sx(float x) { return camScreenX + px(x - camX); }
int sy(float y) { return MID_Y + px(y - camY); }
bool offScreen(int x, int r) { return x + r < 0 || x - r >= SCREEN_W; }

void picture(const uint8_t *bits, int x, int y, uint16_t color)
{
  display().drawBitmap(x - 2, y - 2, bits, 5, 5, color);
}

void drawDart(int x, int y, float angle, bool filled)
{
  auto &d = display();
  const float c = cosf(angle), s = sinf(angle);
  auto at = [&](float along, float side, int &ox, int &oy) {
    ox = x + (int)lroundf(along * c - side * s);
    oy = y + (int)lroundf(along * s + side * c);
  };
  int noseX, noseY, tailX, tailY;
  at(4, 0, noseX, noseY);
  at(-1, 0, tailX, tailY);
  for (int side = -1; side <= 1; side += 2)
  {
    int wingX, wingY;
    at(-3, side * 3, wingX, wingY);
    if (filled)
      d.fillTriangle(noseX, noseY, tailX, tailY, wingX, wingY, W);
    d.drawLine(noseX, noseY, wingX, wingY, W);
    d.drawLine(wingX, wingY, tailX, tailY, W);
  }
}

void drawRock(const SpaceRock &r)
{
  static constexpr int CORNERS = 7;
  auto &d = display();
  const int x = sx(r.x), y = sy(r.y), size = px(r.r);
  if (!r.on || offScreen(x, size + 1))
    return;
  d.fillCircle(x, y, size - 1, X);
  int firstX = 0, firstY = 0, lastX = 0, lastY = 0;
  for (int i = 0; i <= CORNERS; i++)
  {
    int cx = firstX, cy = firstY;
    if (i < CORNERS)
    {
      const float a = r.angle + i * (float)TWO_PI / CORNERS, len = r.r * ((r.shape >> i) & 1 ? 1.1f : 0.85f);
      cx = x + px(cosf(a) * len);
      cy = y + px(sinf(a) * len);
    }
    if (i == 0)
    {
      firstX = cx;
      firstY = cy;
    }
    else
      d.drawLine(lastX, lastY, cx, cy, W);
    lastX = cx;
    lastY = cy;
  }
}

void drawShot(const SpaceBullet &s, float camVx, float camVy)
{
  static constexpr float BACK = 0.02f;            // a streak as long as it flies in this time
  if (s.life > 0)
    display().drawLine(sx(s.x - (s.vx - camVx) * BACK), sy(s.y - (s.vy - camVy) * BACK), sx(s.x), sy(s.y), W);
}

void drawBullet(const SpaceBullet &b)
{
  if (b.life > 0)
    display().fillRect(sx(b.x) - 1, sy(b.y) - 1, 3, 3, W);
}

void drawDebris(const SpaceDebris &debris)
{
  auto &d = display();
  for (const SpaceDebris::Chip &c : debris.chips)
    if (c.life > 0)
      d.drawPixel(sx(c.x), sy(c.y), W);
  for (const SpaceDebris::Ring &r : debris.rings)
    if (r.age < SpaceDebris::RING_S && !offScreen(sx(r.x), 20))
      d.drawCircle(sx(r.x), sy(r.y), px(r.size * (0.5f + r.age / SpaceDebris::RING_S)), W);
  for (const SpaceDebris::Label &l : debris.labels)
    if (l.age < SpaceDebris::LABEL_S)
    {
      const String points(l.points);
      const int w = gameTinyWidth(points), x = sx(l.x) - w / 2, y = sy(l.y) - GAME_TINY_H / 2;
      d.fillRect(x - 1, y - 1, w + 2, GAME_TINY_H + 2, X);
      gameTinyDraw(points, x, y);
    }
}

void drawScoreAndCombo(int points, int multiplier, float comboLeft)
{
  const String score(points);
  gameTinyDraw(score, SCREEN_W - gameTinyWidth(score), ROW1_Y);
  if (!multiplier)
    return;
  gameTinyDraw("x" + String(multiplier), COMBO_X, ROW2_Y);
  const int w = lroundf(COMBO_BAR_W * comboLeft);
  display().fillRect(COMBO_X - 2 - w, ROW2_Y + 2, w, 2, W);
}

}
