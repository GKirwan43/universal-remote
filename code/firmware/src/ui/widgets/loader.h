#pragma once

// "Loading" indicator: five tiles that flip over one after another in a rolling wave
// (solid -> hollow -> solid), like split-flap cards. No circles, no progress value; it just
// says "working".
//
//   draw():  loaderDraw();         // centred below the header
//            loaderDraw(true);     // centred on the whole screen, for when there is no header
//
// Animates from millis(), so it only needs to be drawn every frame; there is no state to reset.
void loaderDraw(bool wholeScreen = false);
