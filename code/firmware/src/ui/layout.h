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

// Width of the ink of `s`, without the last glyph's trailing space. For centring text.
inline int textWidth(const char *s) { return (int)strlen(s) * FONT_W - 1; }
