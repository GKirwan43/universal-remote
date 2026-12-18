#include <Arduino.h>
#include "drivers/sound.h"
#include "config/board.h"

// Each note sounds for most of its length, then goes quiet briefly so repeated notes
// (c,c,c) are heard separately instead of as one long note.
static constexpr uint32_t GAP_DIV    = 10;     // gap = 1/10 of the note...
static constexpr uint32_t GAP_MAX_MS = 40;     // ...capped at this

// Octave 8 (C8..B8) in Hz; lower octaves halve it.
static constexpr uint16_t OCTAVE8[12] = {4186, 4435, 4699, 4978, 5274, 5588,
                                         5920, 6272, 6645, 7040, 7459, 7902};
static constexpr int8_t SEMITONE[7] = {9, 11, 0, 2, 4, 5, 7};   // a..g -> semitones above C

enum Phase : uint8_t { IDLE, SOUNDING, GAP };

static Phase    phase = IDLE;
static uint32_t phaseEnd;           // millis() when the current phase ends
static uint32_t gapMs;              // silence after the current note
static const char *pos = nullptr;   // next note of the tune, null when playing a single beep

// Tune defaults from the RTTTL header.
static int      defLen, defOct;
static uint32_t wholeMs;            // length of a whole note

static bool enabled() { return PIN_BUZZER >= 0; }

static int readNum(const char *&p)
{
  int n = 0;
  while (isdigit((unsigned char)*p))
    n = n * 10 + (*p++ - '0');
  return n;
}

// Phases chain off the previous end time, so the tempo doesn't drift with loop jitter.
static void startPhase(Phase p, uint32_t ms)
{
  phase = p;
  phaseEnd += ms;
}

// Read one note at `pos`. Returns false at the end of the tune; hz = 0 for a rest.
static bool parseNote(uint16_t &hz, uint32_t &ms)
{
  while (*pos == ',' || *pos == ' ')
    pos++;
  if (!*pos)
    return false;

  int len = readNum(pos);
  if (len <= 0)
    len = defLen;

  const char c = tolower((unsigned char)*pos++);
  int semi = (c >= 'a' && c <= 'g') ? SEMITONE[c - 'a'] : -1;   // anything else: rest
  if (*pos == '#')
  {
    pos++;
    if (semi >= 0)
      semi++;
  }
  bool dotted = false;
  if (*pos == '.')                  // the dot may come before the octave ("4c.6")...
  {
    dotted = true;
    pos++;
  }
  int oct = readNum(pos);
  if (oct <= 0)
    oct = defOct;
  if (*pos == '.')                  // ...or after it ("4c6.")
  {
    dotted = true;
    pos++;
  }
  while (*pos && *pos != ',')       // skip anything unrecognised
    pos++;

  ms = wholeMs / len;
  if (dotted)
    ms += ms / 2;

  hz = 0;
  if (semi >= 0)
  {
    if (semi == 12)                 // b# = c of the next octave
    {
      semi = 0;
      oct++;
    }
    hz = OCTAVE8[semi] >> (8 - constrain(oct, 0, 8));
  }
  return true;
}

// Start the next note of the tune. Returns false at the end.
static bool nextNote()
{
  uint16_t hz;
  uint32_t ms;
  if (!pos || !parseNote(hz, ms))
    return false;

  if (hz)
  {
    gapMs = min(ms / GAP_DIV, GAP_MAX_MS);
    tone(PIN_BUZZER, hz);
  }
  else
  {
    gapMs = 0;
    noTone(PIN_BUZZER);
  }
  startPhase(SOUNDING, ms - gapMs);
  return true;
}

void soundBegin()
{
  if (!enabled())
    return;
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
}

void soundStop()
{
  if (enabled() && phase != IDLE)
    noTone(PIN_BUZZER);
  phase = IDLE;
  pos = nullptr;
}

void soundPlay(const char *rtttl)
{
  soundStop();
  if (!enabled() || !rtttl)
    return;

  // Header: "name:d=4,o=5,b=120:"
  const char *p = strchr(rtttl, ':');
  if (!p)
    return;
  p++;
  defLen = 4;                       // RTTTL's official defaults
  defOct = 6;
  int bpm = 63;
  while (*p && *p != ':')
  {
    const char key = tolower((unsigned char)*p++);
    if (*p == '=')
      p++;
    const int v = readNum(p);
    if (v > 0)
    {
      if (key == 'd') defLen = v;
      if (key == 'o') defOct = v;
      if (key == 'b') bpm = v;
    }
    while (*p && *p != ',' && *p != ':')
      p++;
    if (*p == ',')
      p++;
  }
  if (*p != ':')
    return;

  pos = p + 1;
  wholeMs = 240000UL / bpm;
  phaseEnd = millis();
  if (!nextNote())
    soundStop();
}

void soundTone(uint16_t hz, uint16_t ms)
{
  soundStop();
  if (!enabled() || hz == 0 || ms == 0)
    return;
  tone(PIN_BUZZER, hz);
  gapMs = 0;
  phaseEnd = millis();
  startPhase(SOUNDING, ms);
}

bool soundPlaying() { return phase != IDLE; }

void soundUpdate()
{
  if (phase == IDLE || (int32_t)(millis() - phaseEnd) < 0)
    return;

  if (phase == SOUNDING && gapMs > 0)
  {
    noTone(PIN_BUZZER);
    startPhase(GAP, gapMs);
  }
  else if (!nextNote())
    soundStop();
}
