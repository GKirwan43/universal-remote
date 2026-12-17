#pragma once
#include "drivers/buttons.h"

// Bench input: drive the UI from the serial monitor when no buttons are wired.
// Arrows (ESC [ A/B/C/D), WASD, Enter = centre, Backspace / b = back.
Button serialKeysPoll();
