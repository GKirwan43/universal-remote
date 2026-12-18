#pragma once

// Top bar: "<" at the left edge when Back is available, page name straight after it (or at the
// left edge on the root page), Wi-Fi and battery on the right. Names that would hit the icons end in ".".
void drawHeader(const char *pageName, bool canGoBack);

// Just the page name, centred (for screens like Setup where status icons mean nothing yet).
void drawHeaderTitle(const char *pageName);
