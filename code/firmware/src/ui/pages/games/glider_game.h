#pragma once
#include <stdint.h>
#include "ui/pages/games/space_common.h"
#include "ui/pages/games/glider_track.h"

// The rules of Glider, without the screen, sound or clock (see glider_page for those). A port of the
// web game of the same name.
//
// Distances are in the web game's units (see space_common.h); what would be too small to see at that scale is
// a little bigger. Times are in seconds.
// The ship stays at one place on the screen, and flies right through a world that is made up ahead of it.

struct GliderPlanet { float angle, speed, orbit, r, flash; uint8_t hitsLeft; };   // hitsLeft 0 = shot to pieces
struct GliderSun    { bool on; float x, y, r; uint8_t planets; GliderPlanet planet[2]; };
struct GliderBody   { float x, y, r, range, strength; GliderPlanet *planet; };    // a sun if planet is null
struct GliderRaider                               // the enemy ship
{
  bool on, seen, attacking;
  float ox, oy;                                   // from the player's ship
  float orbit, orbitSpeed, fireIn, heading, wobble;
};

// Things that last a while. The first four are also the power-ups.
enum class Effect : uint8_t { Shield, Rapid, Repel, Life, Boost, Ammo, Freeze, Saved, Count, None = Count };

struct GliderGame : SpaceGame
{
  static constexpr int SHIP_PX = 20;                // the ship's place across the field; it is always halfway down
  static constexpr float BEHIND = SHIP_PX * space::UNITS, AHEAD = (space::FIELD_W - SHIP_PX) * space::UNITS;
  static constexpr float HALF_H = space::FIELD_H / 2 * space::UNITS;

  static constexpr int SUNS = 3, ROCKS = 10, SHOTS = 12, BULLETS = 6, COINS = 6;
  static constexpr float REPEL_R = 165;             // nothing gets closer than this
  static constexpr int BOOST_HALF_LENGTH = 130;
  static constexpr float COMBO_S = 1.5f;            // to land the next kill in
  static constexpr int AMMO_TIERS = 5;

  GliderTrack track;
  float x, y, vx, vy;                               // the ship
  float angle;                                      // of its nose: 0 = right, positive = down
  float time;
  bool extraLife;
  float ammo;                                       // 0..ammoCap()
  int ammoTier, coins;                              // coins towards the next tier
  int combo;                                        // kills in a row
  float comboLeft;

  GliderBody bodies[SUNS * 3];                      // the suns and planets around, where they are now
  int bodyCount;
  SpaceRock rocks[ROCKS];
  SpaceBullet shots[SHOTS], bullets[BULLETS];      // the ship's and the raider's
  GliderRaider raider;
  // One of each of these is enough: they are further apart than the screen is wide.
  struct { bool on; float x, y, r; } ice;
  struct { bool on; float x, y; } pad;              // the lane bends with the track: see padY()
  struct { bool on; float x, y; Effect kind; } powerUp;
  struct { uint8_t on; float x[COINS], y[COINS]; } coinLine;   // `on`: one bit per coin

  void reset();
  bool step(int steer, bool firing);                // steer: -1 up, 1 down, 0 level out. false = destroyed
  void fire();                                      // one shot, if the gun is ready

  int score() const { return (int)(furthest / UNITS_PER_POINT) + bonus; }
  bool on(Effect e) const { return left[(int)e] > 0; }
  float fraction(Effect e) const;                   // of its time left, 1..0
  Effect latestEffect() const;                      // the last one to start that is still on
  int multiplier() const;
  float ammoCap() const { return 1 + 0.25f * ammoTier; }
  float intensity() const;                          // how much is going on, 0..1, for the music
  int coinsNeeded() const;                          // for the next tier; 0 when there are no more
  float padY(float atX) const { return pad.y + track.mid(atX) - track.mid(pad.x); }

private:
  static constexpr int UNITS_PER_POINT = 50;
  enum Kind : uint8_t { SUN, ICE, PAD, POWER_UP, COIN_LINE, KINDS };

  GliderSun suns[SUNS];
  float driftX, driftY;                             // extra speed from gravity
  float furthest;
  int bonus;
  float left[(int)Effect::Count];                   // seconds left of each effect
  float startedAt[(int)Effect::Count];
  float cooldown, raiderIn;
  bool onPad;
  int cell[KINDS];                                  // the next one of each kind to place...
  float nextX[KINDS];                               // ...and where

  void start(Effect e);
  void award(float atX, float atY, int points);
  float progress() const;

  void placeAhead();
  void place(Kind k, float atX);
  void placeSun(float atX);
  bool tryIce(float atX, float r);                  // these place it if a random spot is free
  bool tryPad(float atX);
  bool tryPowerUp(float atX);
  bool tryCoins(float atX);
  bool isClear(float atX, float atY, float r) const;
  float across(float atX, float margin) const;
  void placeRock(float atX);

  bool visible(float atX, float atY) const;
  void moveBodies();
  void gravity(float atX, float atY, float &toVx, float &toVy, float scale = 1) const;
  template <typename T> void repel(T &thing, float r) const;

  bool survives(bool shieldHelps);
  void fly(int steer);
  void pickUp();
  bool hitScenery();
  bool shotHits(const SpaceBullet &s, float fromX, float fromY);
  void moveShots(bool firing);
  bool moveRocks();
  void moveRaider();
  void raiderFires();
  bool moveBullets();
};
