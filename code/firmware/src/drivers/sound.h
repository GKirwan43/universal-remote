#pragma once
#include <stdint.h>

// The speaker: a passive buzzer driven with a square wave, one note at a time.
// Pin is PIN_BUZZER in config/board.h; with -1 every call here does nothing.

void soundBegin();
void soundUpdate();                         // call every loop: ends a beep on time

void soundTone(uint16_t hz, uint16_t ms);   // one beep, without waiting for it (replaces the one that is playing)

// Or something that makes up what to play as it goes, such as a game's music. It is asked for the next
// SOUND_TICK_MS on a timer of its own, so it keeps time while a frame is being drawn; it must be quick, and
// what it shares with the rest of the program must be safe to read from there. Beeps are silent while there
// is one.
constexpr uint32_t SOUND_TICK_MS = 8;
constexpr uint16_t SOUND_LOUD = 512;        // the loudest: high for half of each wave (of 1024)
struct SoundOut { uint16_t hz, duty; };     // hz 0 = silence; a lower duty is quieter and thinner
using SoundSource = SoundOut (*)();
void soundSource(SoundSource source);       // null = none; once this returns the old one isn't called any more
