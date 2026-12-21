#pragma once
#include "ui/layout.h"
#include "ui/pages/games/space_common.h"

// What Glider and Box Blaster draw alike. Only for glider_draw.cpp and blaster_draw.cpp.
namespace sprites
{
  constexpr int MID_Y = BODY_Y + BODY_H / 2;               // the middle of the field, on the screen

  void setCamera(float x, float y, int screenX);           // (x, y) in the world is at (screenX, MID_Y) on the screen
  int px(float units);                              // a length, in pixels
  int sx(float x);                                  // where a place in the world is on the screen
  int sy(float y);
  bool offScreen(int x, int r);

  // On the screen
  constexpr uint8_t HEART[5] = {0xD8, 0xF8, 0xF8, 0x70, 0x20};
  void picture(const uint8_t *bits, int x, int y, uint16_t color = 1);   // 5 x 5, one byte per row, centred on (x, y)
  void drawDart(int x, int y, float angle, bool filled);   // a ship, with its nose at `angle`: the player's is filled

  // In the world; nothing if they are gone
  void drawRock(const SpaceRock &r);
  void drawShot(const SpaceBullet &s, float camVx, float camVy);   // the player's: a streak
  void drawBullet(const SpaceBullet &b);                  // an enemy's
  void drawDebris(const SpaceDebris &debris);

  // The header has two rows of tiny text. At the right: the score, and below it the combo and its time left.
  constexpr int ROW1_Y = 2, ROW2_Y = 9;
  constexpr int COMBO_X = SCREEN_W - 7, COMBO_BAR_W = 12;
  constexpr int COMBO_END = COMBO_X - COMBO_BAR_W;         // the combo takes the space from here to the edge
  void drawScoreAndCombo(int score, int multiplier, float comboLeft);   // multiplier 0 = no combo; left: 1..0
}
