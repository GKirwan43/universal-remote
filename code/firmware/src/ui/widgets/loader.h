#pragma once

// "Loading" indicator: five tiles that flip over one after another in a rolling wave
// (solid -> hollow -> solid), like split-flap cards. No circles, no progress value; it just
// says "working".
//
//   draw():  loaderDraw();                 // centred in the page body
//            loaderDraw("Connecting");     // with a short label underneath (max 20 chars)
//
// Animates from millis(), so it only needs to be drawn every frame; there is no state to reset.
// Draws inside the page body only.
void loaderDraw(const char *label = nullptr);
