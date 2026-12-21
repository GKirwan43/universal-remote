#pragma once
#include "config/board.h"
#include <string.h>

// Two-colour panel: the top 16 pixel rows are yellow (header), the remaining 48 are blue (page body).
// The colour change is the divider.
constexpr int HEADER_H = 16;
constexpr int BODY_Y   = HEADER_H;
constexpr int BODY_H   = SCREEN_H - HEADER_H;

// Default GFX font at text size 1. Each glyph includes 1 px of trailing space.
constexpr int FONT_W = 6;
constexpr int FONT_H = 8;
// Rows of ink above the baseline. The 8th row is only used by descenders (g, p, y), so centre
// text on this, not FONT_H, or it looks high.
constexpr int FONT_INK_H = 7;

// Where to centre something that is alone below a header: halfway between the header's text (not its band,
// which has 4 empty rows under the text) and the bottom of the screen, then up a little: the header is mostly
// empty, so the eye counts it as space above and the exact middle looks too low.
constexpr int HEADER_INK_END = (HEADER_H + FONT_H) / 2;   // first row under the header's text
constexpr int BODY_CY_LIFT = 2;
constexpr int BODY_CY = (HEADER_INK_END + SCREEN_H) / 2 - BODY_CY_LIFT;

// Width of the ink of `s`, without the last glyph's trailing space. For centring text.
inline int textWidth(const char *s) { return (int)strlen(s) * FONT_W - 1; }
