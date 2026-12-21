#pragma once

// Logical buttons. Wired GPIO -> GND (internal pull-up, pressed = LOW).
// Enum order must match BTN_PINS in config/board.h.
enum Button : int { BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_CENTRE, BTN_BACK, BTN_NONE = -1 };

void buttonsBegin();

// Call every loop. Returns one press per call (physical buttons, debounced, or the
// serial keyboard), or BTN_NONE.
Button buttonsPoll();

// Is it down right now? For games: everything else should use the presses from buttonsPoll().
bool buttonHeld(Button b);
