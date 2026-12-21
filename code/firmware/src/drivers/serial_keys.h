#pragma once
#include "drivers/buttons.h"

// Bench input: drive the UI from the serial monitor when no buttons are wired.
// Arrows (ESC [ A/B/C/D), WASD, Enter = centre, Backspace / b = back.
Button serialKeysPoll();

// Is it down right now, as far as the auto-repeat shows? There is a gap in it after the first press.
bool serialKeyHeld(Button b);
