#pragma once
#include "ui/pages/games/space_common.h"

// The music and sounds of Glider and Box Blaster, an 8-bit version of the web games'. Like there, the music
// is composed as it plays: each track (space_tunes.h) has its own key, tempo, chords and rhythms, and every
// eight bars it picks new ones. It gets busier with the intensity, and a game's effects can bend it.
//
// The buzzer plays one note at a time, so the lead, arpeggio and bass take very quick turns, drums cut in
// at the start of a step, and a sound effect takes over while it lasts. All of it runs on the sound driver's
// timer (soundSource), so these calls only leave a note of what is wanted.

enum class SpaceScene : uint8_t { None, Menu, Glider, Blaster, Over };   // None: sounds only
enum SpaceBend : uint8_t { BEND_BOOST, BEND_SHIELD, BEND_RAPID, BEND_REPEL, BEND_FREEZE, BENDS };

void spaceMusicPlay(SpaceScene scene);         // also carries on after a pause
void spaceMusicPause();                         // silence, keeping its place
void spaceMusicStop();                          // everything off: call when leaving the page
void spaceMusicFollow(float intensity, uint8_t bends = 0);   // each step: 0..1, and a bit (1 << SpaceBend) per effect
void spaceSound(SpaceEvent e, float coins = 0);   // coins: how near the next upgrade is, 0..1, for Coin
