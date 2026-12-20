#pragma once
#include <Arduino.h>
#include <vector>
#include "drivers/buttons.h"

// A message box with an OK button, over the whole page body (errors, "not set up", ...).
// The page behind keeps running, but is hidden and gets no buttons until the box is closed.
// OK or Back closes it; Up / Down scroll text longer than three lines.
//
// Two uses:
//   modalShow(text)         something failed while the page was in use: closing the box returns to it.
//   modalShow(text, true)   the page has nothing to show: closing the box closes the page too.
//                           If the page gets going after all, it calls modalClear().
// ui.cpp draws the box and passes it the buttons.
void modalShow(const String &text, bool closesPage = false);   // replaces any message already showing
void modalClear();                    // remove it without a button press
bool modalOpen();                     // waiting for OK: buttons go to modalHandle()
void modalDraw();                     // draws nothing when there is no message
bool modalHandle(Button b);           // true = the box was closed and the page should close too

// Just the box, for a page that handles its own buttons (a game's "Paused"): up to three lines of
// text, 20 characters each, above one button. Fills the page body.
void modalBox(const std::vector<String> &lines, const char *button);
