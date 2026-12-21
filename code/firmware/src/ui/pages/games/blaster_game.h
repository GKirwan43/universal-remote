#pragma once
#include <stdint.h>
#include "ui/pages/games/space_common.h"

// The rules of Box Blaster, without the screen, sound or clock (see blaster_page for those). A port of the
// game on the web site's home page: score as much as you can in 45 seconds by shooting the boxes that drift
// about. Red ships shoot back, and rocks drift through. Distances are in the web game's units (see
// space_common.h), from the top-left corner of the field; times are in seconds.
//
// There, the ship follows the mouse and shoots where you click. Here the ship is flown with the arrows, and
// shoots the way it was last flown: at what is nearest within AIM_CONE of there, or straight on.

struct BlasterBox
{
  float x, y, vx, vy, size;                         // size: half its width
  float turn, tilt, turnSpeed, tiltSpeed;
  float age;                                        // since it began to appear; below 0 = not yet there
  float gone;                                       // since it was destroyed; 0 = it isn't
  float kick;                                       // 1..0 after a hit that didn't destroy it
  uint8_t hitsLeft;

  bool canBeHit() const;
  float scale() const;                              // of its size: it grows, shrinks and swells
};

struct BlasterEnemy
{
  uint8_t hitsLeft;                                 // 0 = no enemy
  float x, y, vx, vy, toX, toY, angle;
  float age, fireIn, moveIn;
};

struct BlasterGame : SpaceGame
{
  static constexpr float W = space::FIELD_W * space::UNITS, H = space::FIELD_H * space::UNITS;
  static constexpr int BOXES = 5, ROCKS = 12, ENEMIES = 3, SHOTS = 8, BULLETS = 12;
  static constexpr int LIVES = 3;
  static constexpr float ROUND_S = 45, COMBO_S = 2.5f;   // COMBO_S: to destroy the next box in
  static constexpr float FLASH_S = 0.1f;            // as a round starts, and as it ends

  float x, y, vx, vy, angle;                        // the ship
  float time, timeLeft;
  float sinceFlash;
  float safe;                                       // seconds that nothing can take another life
  int lives;                                        // 0 = destroyed
  int score, combo;
  float comboLeft;
  struct { bool on; float x, y, r; } target;        // what the gun is aimed at

  BlasterBox boxes[BOXES];
  SpaceRock rocks[ROCKS];
  BlasterEnemy enemies[ENEMIES];
  SpaceBullet shots[SHOTS], bullets[BULLETS];      // the ship's and the enemies'

  void reset();
  void step(int steerX, int steerY, bool firing);   // steer: -1, 0 or 1. Goes on after the end, without the ship
  void fire();                                      // one shot, if the gun is ready

  bool over() const { return lives == 0 || timeLeft <= 0; }
  int multiplier() const;
  float intensity() const;                          // how much is going on, 0..1, for the music

private:
  float faceX, faceY;                               // the way it was last flown
  float cooldown, rockIn, enemyIn;

  float pace() const;                               // how much faster everything comes than at the start
  void end();
  void award(float atX, float atY, int points);
  void placeBox(BlasterBox &b, float age);
  void fly(int steerX, int steerY);
  void aim();
  bool shotHits(const SpaceBullet &s, float fromX, float fromY);
  void moveShots();
  void moveBoxes();
  void moveRocks();
  void moveEnemies();
  void moveBullets();
};
