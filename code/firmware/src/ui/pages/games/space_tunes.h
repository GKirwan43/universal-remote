#pragma once
#include <stdint.h>

// The tracks of Glider's and Box Blaster's music, with the web game's numbers. Only for space_music.cpp.

// A chord: semitones above the key's root, and its kind.
enum ChordKind : uint8_t { M7, MAJ7, ADD9, DOM };
static constexpr uint8_t CHORD_TONES[][4] = {{0, 3, 7, 10}, {0, 4, 7, 11}, {0, 4, 7, 14}, {0, 4, 7, 10}};
struct Chord { uint8_t root; ChordKind kind; };

enum ArpMode : uint8_t { NO_ARP, UP, UP_DOWN, SKIP, RANDOM };

// The steps of a bar (0..15), or semitones of a scale, as bits. Lists of them end at the first 0.
template <typename... T>
constexpr uint16_t steps(T... n) { return (0 | ... | (1 << n)); }

struct Range { float low, high; };               // where something starts to come in, and is fully in

struct Track
{
  uint8_t base;                                  // MIDI note of the key's root
  uint8_t bpmLow, bpmHigh;                       // at no and full intensity
  uint8_t calm, count;                           // of the progressions: those after `calm` are the tense ones
  Chord progressions[6][4];                      // one chord per bar
  uint16_t scale;                                // what the lead may use besides the chord
  Range bassIn, arpIn, drumsIn, leadIn;          // by intensity

  uint16_t bass[3];
  float bassFrom, bassLength;                    // intensity; steps
  uint16_t bassOctave;                           // steps that may jump an octave...
  float bassOctaveChance;                        // ...and how often

  uint8_t arpGridLow, arpGridHigh;               // steps between notes below and above arpDenseAt
  float arpDenseAt;
  ArpMode arpModes[4];
  uint8_t arpOctave;                             // semitones
  float arpLength, arpChance;                    // in grid steps; of a note off the beat

  uint16_t kick[3], kickDrive;                   // calmer ones, and the one from driveAt
  float driveAt, clapAt, snareAt, hatMidAt, hatDenseAt;

  uint16_t lead[6];
  uint8_t leadOctave;                            // semitones
  float leadLength;
};

static constexpr uint16_t MINOR = steps(0, 3, 5, 7, 10), MAJOR = steps(0, 2, 4, 7, 9);
static constexpr uint16_t EIGHTHS = steps(0, 2, 4, 6, 8, 10, 12, 14), BEATS = steps(0, 4, 8, 12);
static constexpr float NEVER = 9;

// The start screen: bright, upbeat G major.
static constexpr Track IGNITION = {
  43, 128, 128, 3, 3,
  {{{0, MAJ7}, {9, M7}, {5, ADD9}, {7, ADD9}}, {{0, MAJ7}, {4, M7}, {5, ADD9}, {7, ADD9}}, {{5, ADD9}, {0, MAJ7}, {2, M7}, {7, ADD9}}},
  MAJOR, {0, 0.1f}, {0, 0.1f}, {0, 0.2f}, {0.2f, 0.4f},
  {EIGHTHS, steps(0, 3, 4, 7, 8, 11, 12, 15)}, 0, 1.2f, steps(2, 6, 10, 14), 0.5f,
  1, 1, 1, {UP, UP_DOWN}, 0, 1.1f, 0.75f,
  {BEATS}, BEATS, 0.35f, 0.2f, 0.3f, 0.3f, 0.5f,
  {steps(0, 3, 6, 8, 11, 14), steps(0, 2, 4, 7, 10, 12), steps(3, 6, 10, 13)}, 0, 1,
};

// The game-over screen: a slow, sad A minor. No drums.
static constexpr Track REQUIEM = {
  33, 62, 62, 3, 3,
  {{{0, M7}, {8, MAJ7}, {5, M7}, {7, DOM}}, {{0, M7}, {5, M7}, {8, MAJ7}, {3, MAJ7}}, {{8, MAJ7}, {3, MAJ7}, {5, M7}, {0, M7}}},
  MINOR, {0, 0.1f}, {0.05f, 0.2f}, {8, 9}, {0.2f, 0.3f},
  {steps(0)}, 0, 6, 0, 0,
  8, 8, 1, {UP_DOWN, UP}, 12, 0.7f, 0.5f,
  {}, 0, NEVER, NEVER, NEVER, NEVER, NEVER,
  {steps(0), steps(0, 8), steps(6)}, 12, 1,
};

// A run of Glider gets one of these, never the same twice in a row.
static constexpr Track GLIDER_TRACKS[] = {
  // Drift: a wide, floating D dorian
  {
    38, 104, 134, 4, 6,
    {{{0, M7}, {8, MAJ7}, {3, MAJ7}, {10, ADD9}}, {{0, M7}, {5, M7}, {8, MAJ7}, {7, M7}}, {{0, M7}, {3, MAJ7}, {10, ADD9}, {5, ADD9}},
     {{5, M7}, {0, M7}, {8, MAJ7}, {3, MAJ7}}, {{0, M7}, {8, MAJ7}, {5, M7}, {7, DOM}}, {{0, M7}, {1, MAJ7}, {8, MAJ7}, {10, ADD9}}},
    MINOR, {0.02f, 0.18f}, {0.08f, 0.3f}, {0.2f, 0.4f}, {0.5f, 0.75f},
    {EIGHTHS, steps(0, 3, 6, 8, 11, 14)}, 0.2f, 1.7f, steps(6, 14), 0.4f,
    2, 1, 0.5f, {UP, UP_DOWN, SKIP, RANDOM}, 0, 1.4f, 0.5f,
    {steps(0, 10), steps(0, 6, 10), steps(0, 3, 10, 13)}, BEATS, 0.5f, 0.3f, 0.5f, 0.45f, 0.6f,
    {steps(0, 3, 6, 10), steps(0, 4, 8, 11), steps(0, 6, 8, 14), steps(2, 6, 10, 12), steps(0, 3, 8, 10, 12), steps(0, 2, 4, 8)}, 0, 1.15f,
  },
  // Neon: bright A minor synthwave
  {
    33, 112, 146, 4, 6,
    {{{0, M7}, {8, MAJ7}, {3, MAJ7}, {10, ADD9}}, {{0, M7}, {5, M7}, {8, MAJ7}, {7, DOM}}, {{8, MAJ7}, {3, MAJ7}, {10, ADD9}, {0, M7}},
     {{0, M7}, {10, ADD9}, {8, MAJ7}, {10, ADD9}}, {{0, M7}, {8, MAJ7}, {5, M7}, {7, DOM}}, {{0, M7}, {7, M7}, {8, MAJ7}, {7, DOM}}},
    MINOR, {0, 0.14f}, {0, 0.18f}, {0.08f, 0.28f}, {0.4f, 0.65f},
    {EIGHTHS, steps(0, 3, 4, 7, 8, 11, 12, 15), steps(0, 2, 3, 6, 8, 10, 11, 14)}, 0, 1.2f, steps(2, 6, 10, 14), 0.5f,
    1, 1, 1, {UP, UP_DOWN}, 0, 1.1f, 0.75f,
    {BEATS}, BEATS, 0.35f, 0.2f, 0.35f, 0.3f, 0.5f,
    {steps(0, 3, 6, 8, 11, 14), steps(0, 2, 4, 7, 10, 12), steps(3, 6, 10, 13), steps(0, 6, 8, 12, 14)}, 0, 1,
  },
  // Orbital: warm, hopeful F major with a breakbeat
  {
    41, 100, 130, 4, 6,
    {{{0, MAJ7}, {9, M7}, {5, MAJ7}, {7, ADD9}}, {{0, MAJ7}, {4, M7}, {5, MAJ7}, {7, ADD9}}, {{0, MAJ7}, {7, ADD9}, {9, M7}, {5, MAJ7}},
     {{9, M7}, {5, MAJ7}, {0, MAJ7}, {7, ADD9}}, {{0, MAJ7}, {5, MAJ7}, {2, M7}, {7, DOM}}, {{9, M7}, {2, M7}, {7, DOM}, {0, MAJ7}}},
    MAJOR, {0.02f, 0.16f}, {0, 0.22f}, {0.15f, 0.35f}, {0.4f, 0.7f},
    {steps(0, 3, 6, 10, 12), steps(0, 4, 7, 10), steps(0, 3, 8, 11, 14)}, 0.2f, 1.4f, steps(6, 14), 0.5f,
    2, 1, 0.55f, {UP_DOWN, UP, SKIP}, 12, 1, 0.55f,
    {steps(0, 7, 10), steps(0, 6, 10), steps(0, 10, 13)}, steps(0, 6, 10), 0.5f, 0.3f, 0.4f, 0.4f, 0.6f,
    {steps(0, 3, 6, 10), steps(0, 4, 7, 11), steps(2, 5, 8, 12), steps(0, 6, 9, 14)}, 0, 0.9f,
  },
};

// A round of Box Blaster gets one of these: the first always Hero, and then also never the same twice in a row.
static constexpr Track BLASTER_TRACKS[] = {
  // Hero: the main theme, a bright D major
  {
    38, 112, 140, 4, 6,
    {{{0, MAJ7}, {9, M7}, {5, ADD9}, {7, ADD9}}, {{0, MAJ7}, {5, ADD9}, {9, M7}, {7, ADD9}}, {{5, ADD9}, {0, MAJ7}, {4, M7}, {7, ADD9}},
     {{0, MAJ7}, {4, M7}, {5, ADD9}, {7, ADD9}}, {{9, M7}, {5, ADD9}, {2, M7}, {7, DOM}}, {{9, M7}, {4, M7}, {5, ADD9}, {7, DOM}}},
    MAJOR, {0, 0.1f}, {0, 0.1f}, {0, 0.2f}, {0.15f, 0.4f},
    {BEATS, steps(0, 3, 8, 11), steps(0, 2, 4, 8, 10, 12)}, 0, 1.4f, steps(6, 14), 0.4f,
    2, 1, 0.5f, {UP, UP_DOWN}, 12, 1.2f, 0.6f,
    {steps(0, 8), steps(0, 6, 10)}, BEATS, 0.4f, 0.25f, 0.4f, 0.35f, 0.6f,
    {BEATS, steps(0, 3, 6, 8, 11), steps(0, 6, 8, 14), steps(0, 4, 6, 10)}, 0, 1.3f,
  },
  // Pulsar: driving E minor with a galloping bass
  {
    40, 120, 152, 4, 6,
    {{{0, M7}, {8, MAJ7}, {3, MAJ7}, {10, ADD9}}, {{0, M7}, {5, M7}, {8, MAJ7}, {7, DOM}}, {{8, MAJ7}, {3, MAJ7}, {10, ADD9}, {0, M7}},
     {{0, M7}, {3, MAJ7}, {7, M7}, {8, MAJ7}}, {{0, M7}, {1, MAJ7}, {7, DOM}, {0, M7}}, {{0, M7}, {8, MAJ7}, {7, DOM}, {7, DOM}}},
    MINOR, {0, 0.12f}, {0, 0.15f}, {0.05f, 0.25f}, {0.3f, 0.55f},
    {steps(0, 3, 6, 8, 11, 14), steps(0, 2, 3, 6, 8, 10, 11, 14), steps(0, 4, 6, 8, 12, 14)}, 0, 1, steps(3, 7, 11, 15), 0.45f,
    1, 1, 1, {UP_DOWN, SKIP, UP}, 12, 0.9f, 0.8f,
    {BEATS, steps(0, 4, 8, 11, 12)}, BEATS, 0.3f, 0.15f, 0.3f, 0.25f, 0.45f,
    {steps(0, 3, 6, 10, 12), steps(0, 2, 6, 8, 11, 14), steps(3, 6, 9, 12), steps(0, 4, 7, 10, 14)}, 0, 0.9f,
  },
  // Afterburn: dark, fast C minor with a breakbeat
  {
    36, 130, 162, 4, 6,
    {{{0, M7}, {8, MAJ7}, {3, MAJ7}, {10, DOM}}, {{0, M7}, {5, M7}, {8, MAJ7}, {7, DOM}}, {{0, M7}, {3, MAJ7}, {7, M7}, {8, MAJ7}},
     {{8, MAJ7}, {3, MAJ7}, {10, DOM}, {0, M7}}, {{0, M7}, {1, MAJ7}, {7, DOM}, {0, M7}}, {{0, M7}, {5, M7}, {7, DOM}, {7, DOM}}},
    MINOR, {0, 0.1f}, {0, 0.12f}, {0.05f, 0.2f}, {0.35f, 0.6f},
    {steps(0, 1, 3, 4, 6, 8, 9, 11, 12, 14), steps(0, 2, 3, 4, 6, 8, 10, 11, 12, 14, 15)}, 0, 0.8f, steps(3, 7, 11), 0.35f,
    1, 1, 1, {RANDOM, SKIP, UP_DOWN}, 12, 0.7f, 0.85f,
    {steps(0, 3, 8, 11), steps(0, 4, 8, 14)}, steps(0, 4, 8, 10, 12), 0.25f, 0.1f, 0.2f, 0.2f, 0.4f,
    {steps(0, 2, 3, 6, 8, 11, 14), steps(0, 3, 4, 7, 10, 12), steps(2, 5, 8, 10, 13), steps(0, 6, 7, 10, 14)}, 0, 0.8f,
  },
};
