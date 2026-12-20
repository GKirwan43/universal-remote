#include "net/ascii.h"

String toAscii(const char *utf8)
{
  static const char LATIN1[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy";   // U+00C0..U+00FF
  String o;
  const uint8_t *p = (const uint8_t *)(utf8 ? utf8 : "");
  while (*p)
  {
    uint32_t cp;
    int n;
    if (*p < 0x80) { cp = *p; n = 1; }
    else if ((*p & 0xE0) == 0xC0) { cp = *p & 0x1F; n = 2; }
    else if ((*p & 0xF0) == 0xE0) { cp = *p & 0x0F; n = 3; }
    else { cp = *p & 0x07; n = 4; }
    int k = 1;
    for (; k < n && (p[k] & 0xC0) == 0x80; k++)
      cp = cp << 6 | (p[k] & 0x3F);
    p += k;
    if (k < n)
      cp = '?';                                  // cut short: not valid UTF-8
    if (cp < 0x80)
      o += (char)cp;
    else if (cp >= 0xC0 && cp <= 0xFF)
      o += LATIN1[cp - 0xC0];
    else if (cp == 0x2018 || cp == 0x2019)
      o += '\'';
    else if (cp == 0x201C || cp == 0x201D)
      o += '"';
    else if (cp == 0x2013 || cp == 0x2014)
      o += '-';
    else if (cp == 0x2026)
      o += "...";
    else if (cp >= 0xA0 && cp < 0xC0)
      o += ' ';
    else
      o += '?';
  }
  return o;
}
