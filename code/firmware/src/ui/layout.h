#pragma once
#include "config/board.h"

// Two-colour panel: the top 16 pixel rows are yellow (header), the remaining 48 are blue (page body).
// The colour change is the divider.
constexpr int HEADER_H = 16;
constexpr int BODY_Y   = HEADER_H;
constexpr int BODY_H   = SCREEN_H - HEADER_H;
