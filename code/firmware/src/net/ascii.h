#pragma once
#include <Arduino.h>

// The screen font is plain ASCII: accented Latin letters lose their accent, curly quotes and
// dashes become straight ones, anything else becomes "?". `utf8` may be null.
String toAscii(const char *utf8);
