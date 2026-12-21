#pragma once
#include "ui/pages/games/blaster_game.h"

// How a round of Box Blaster looks. The field fills the page body.
void blasterDrawField(const BlasterGame &game);

// The readouts, in the place of the page header: pause icon, lives | seconds left | score, combo
void blasterDrawHud(const BlasterGame &game);
