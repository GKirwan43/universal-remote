'use strict';
// The screen font is plain ASCII (net/ascii).
const LATIN1 = 'AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy';
function toAscii(s) {
  let o = '';
  for (const ch of s || '') {
    const cp = ch.codePointAt(0);
    if (cp < 0x80) o += ch;
    else if (cp >= 0xC0 && cp <= 0xFF) o += LATIN1[cp - 0xC0];
    else if (cp === 0x2018 || cp === 0x2019) o += "'";
    else if (cp === 0x201C || cp === 0x201D) o += '"';
    else if (cp === 0x2013 || cp === 0x2014) o += '-';
    else if (cp === 0x2026) o += '...';
    else if (cp >= 0xA0 && cp < 0xC0) o += ' ';
    else o += '?';
  }
  return o;
}

module.exports = toAscii;
