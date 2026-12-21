#pragma once
#include "ui/pages/games/glider_game.h"

// How a game of Glider looks. The field fills the page body.
void gliderDrawField(const GliderGame &game, bool shipAlive);

// The readouts, in the place of the page header, as there's no room for them over the field:
//   pause icon | ammo: longer with each upgrade    | the latest effect    | score
//              | coins towards the next upgrade    | and its time left    | extra life, combo and its time left
void gliderDrawHud(const GliderGame &game);
