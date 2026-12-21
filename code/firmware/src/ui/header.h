#pragma once
#include "ui/icons.h"

// Top bar: at the left edge an icon for what Back does ("<", or pause in a game; null = nothing), the page
// name straight after it, and if `status`, Wi-Fi and battery on the right. Names that don't fit end in ".".
constexpr int HEADER_TEXT_X = 9;         // where the name starts after an icon
void drawHeader(const char *pageName, const Icon *backIcon, bool status = true);
void drawBackIcon(const Icon &icon);     // just that icon

// Just the page name, centred (for screens like Setup where status icons mean nothing yet).
void drawHeaderTitle(const char *pageName);
