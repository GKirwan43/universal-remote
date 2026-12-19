#pragma once
#include <Arduino.h>

// A short message centred in the page body, wrapped at spaces (errors, "not set up", ...).
// Lines that don't fit in the body are left out. Draws inside the page body only.
void messageDraw(const String &text);
