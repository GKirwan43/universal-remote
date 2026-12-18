#pragma once
#include <stdint.h>

// The speaker: a passive buzzer driven with a square wave, one note at a time.
// Pin is PIN_BUZZER in config/board.h; with -1 every call here does nothing.
//
// Tunes are RTTTL strings (the classic ringtone format), so they can be pasted from the web:
//
//   "Name:d=4,o=5,b=120:c,d,e,8f,8g,2a.,p,c6"
//          |   |   |     '- notes: [length]note[#][octave][.], comma separated
//          |   |   '- tempo, quarter notes per minute
//          |   '- default octave (a4 = 440 Hz)
//          '- default length (1 = whole, 2, 4, 8, 16, 32)
//   note = a..g, or p for a rest; # = sharp; . = 1.5x as long.
//
// Playback is non-blocking: call soundUpdate() every loop.

void soundBegin();
void soundUpdate();

void soundPlay(const char *rtttl);          // start a tune (replaces whatever is playing)
void soundTone(uint16_t hz, uint16_t ms);   // one beep (replaces whatever is playing)
void soundStop();
bool soundPlaying();
