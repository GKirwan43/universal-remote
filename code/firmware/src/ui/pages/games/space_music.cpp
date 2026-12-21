#include "ui/pages/games/space_music.h"
#include "ui/pages/games/space_tunes.h"
#include "drivers/sound.h"
#include <Arduino.h>

static constexpr float TICK_S = SOUND_TICK_MS / 1000.0f;

// Loudness, as the share of the wave that is high (SOUND_LOUD at most). The music stays under the sounds.
static constexpr int LEAD_DUTY = 110, ARP_DUTY = 60, BASS_DUTY = 150, PAD_DUTY = 24, DRUM_DUTY = 160, RUN_DUTY = 130;

// ============================ What the game asks for ============================

// Written by the game, read on the sound driver's timer.
static volatile SpaceScene wantedScene;
static volatile bool paused;
static volatile float wantedIntensity;
static volatile uint8_t effectsOn;               // a bit per SpaceBend
static volatile SpaceEvent wantedSound;
static volatile float coinProgress;

static float chance() { return space::rnd(0, 1); }
static float noteHz(float midi) { return 440 * powf(2, (midi - 69) / 12); }

// ============================ Sound effects ============================

// A glide from one pitch to another, or noise around it. `from` 0 = silence; ticks 0 = the end of a sound.
struct Part { uint16_t from, to; uint8_t ticks; bool noise; };
static constexpr Part END = {0, 0, 0, false};
static constexpr Part hold(uint16_t hz, uint8_t ticks) { return {hz, hz, ticks, false}; }
static constexpr Part glide(uint16_t from, uint16_t to, uint8_t ticks) { return {from, to, ticks, false}; }
static constexpr Part noise(uint16_t from, uint16_t to, uint8_t ticks) { return {from, to, ticks, true}; }

static constexpr Part PARTS[] = {                // in the order of SpaceEvent
  END,
  glide(1300, 650, 5), END,                                                                     // Shot
  glide(1300, 800, 4), END,                                                                     // RapidShot
  glide(2200, 1000, 6), END,                                                                    // Pop
  glide(520, 120, 16), END,                                                                     // EnemyShot
  noise(1500, 300, 12), END,                                                                    // SmallRock
  noise(1300, 180, 24), END,                                                 // BigRock
  hold(988, 8), hold(1482, 14), END,                                                            // Coin: climbs with coinProgress
  noise(3200, 3200, 4), hold(0, 5), noise(4400, 4400, 5), glide(1500, 800, 14), END,            // Thaw
  hold(3136, 4), hold(2637, 4), hold(2093, 4), hold(1568, 4), glide(1319, 1280, 20), END,       // Freeze
  glide(150, 80, 4), glide(110, 880, 34), END,                                                  // Boost
  glide(880, 840, 26), hold(0, 14), glide(880, 840, 26), END,                                   // Warning
  hold(523, 9), hold(784, 9), hold(1047, 9), hold(1568, 22), END,                               // GotShield
  hold(659, 6), hold(784, 6), hold(988, 6), hold(1319, 6), hold(1568, 16), END,                 // GotRapid
  glide(220, 1100, 23), hold(740, 10), hold(1109, 24), END,                                     // GotRepel
  hold(523, 11), hold(659, 11), hold(784, 11), hold(1047, 11), hold(1319, 30), END,             // GotLife
  hold(659, 8), hold(831, 8), hold(988, 8), hold(1319, 8), hold(1661, 22), END,                 // AmmoUp
  noise(1600, 160, 48), END,                                                 // Blast
  noise(2500, 200, 15), hold(392, 9), hold(587, 9), hold(784, 9), hold(1175, 25), END,          // Saved
  noise(200, 1200, 45), END,                                                                    // Launch
  noise(250, 1200, 16), hold(392, 9), hold(587, 9), hold(784, 9), hold(1175, 22), END,          // RoundStart
  noise(1500, 500, 45), glide(500, 100, 50), noise(500, 100, 45), END,                            // Destroyed
};

static const Part *part = PARTS;                 // playing now; ticks 0 = none
static int partTick;
static int soundLeft, soundLength;               // in ticks, of all its parts
static SpaceEvent playing;

// Shots, explosions and the launch are soft, and fade out: at full loudness they are harsh.
static int softDuty(SpaceEvent e)               // to start with; 0 = not one of those
{
  switch (e)
  {
    case SpaceEvent::Shot:
    case SpaceEvent::RapidShot: return 100;
    case SpaceEvent::SmallRock:
    case SpaceEvent::Launch:
    case SpaceEvent::RoundStart: return 115;
    case SpaceEvent::BigRock:   return 140;
    case SpaceEvent::Blast:
    case SpaceEvent::Destroyed: return 170;
    default:                     return 0;
  }
}

static uint16_t noisy(float hz) { return hz * (0.5f + chance()); }

static void startSound(SpaceEvent e)
{
  if (part->ticks && e < playing)                // a less important sound doesn't cut off this one
    return;
  playing = e;
  partTick = 0;
  part = PARTS;
  for (int i = 0; i < (int)e; i++)
    while ((part++)->ticks)
      ;
  soundLength = 0;
  for (const Part *p = part; p->ticks; p++)
    soundLength += p->ticks;
  soundLeft = soundLength;
}

static SoundOut soundTick()
{
  const Part &p = *part;
  float hz = p.from;
  if (p.from != p.to)
    hz *= powf((float)p.to / p.from, (float)partTick / p.ticks);
  if (p.noise)
    hz = noisy(hz);
  if (playing == SpaceEvent::Coin)
    hz *= powf(2, coinProgress);
  const int soft = softDuty(playing);
  const uint16_t duty = soft ? soft * soundLeft / soundLength : SOUND_LOUD;
  soundLeft--;
  if (++partTick >= p.ticks)
  {
    part++;
    partTick = 0;
  }
  return {(uint16_t)hz, duty};
}

// ============================ The composer ============================

// How each effect bends the music: tempo, pitch in semitones, intensity, and layers it lifts or drops.
struct Bend { float tempo, pitch, energy, pad, bass, arp, lead; };
static constexpr Bend BEND[BENDS] = {               // in the order of SpaceBend
  {1.03f, 0, 0, 0, 0, 0, 0},
  {1, 0, 0.05f, 0.25f, 0, 0, 0},
  {1.12f, 0, 0.15f, 0, 0, 0.3f, 0},
  {0.97f, -5, 0.1f, 0, 0.4f, 0, 0},
  {0.85f, -2, -0.3f, 0, 0, 0, -0.8f},
};

struct Voice { float hz; int ticks, total; float level; };   // silent when ticks <= 0
enum class Drum : uint8_t { None, Kick, Clap, Hat, Rim, Tom };

static constexpr int8_t KEYS[] = {0, -2, 3, 5, -5};   // shifts a section may move to
static constexpr int RUN_STEPS = 12;                  // the run up the chord that starts a boost

static SpaceScene scene;                        // playing now
static const Track *track = &IGNITION;
static int step, bar, section;                   // step of the bar, bars so far, bar of the section
static float stepIn;                             // seconds until the next step
static float intensity, energy;                  // eased; energy = with the effects added
static float bent[BENDS];                        // how much of each effect is in, 0..1
static float pitch;                              // what they do to it, as a factor
static bool wasBoosting;
static int runStep;

static const Chord *progression;
static Chord chord;
static int key, arpCount, bassStyle, kickStyle, leadStyle, leadNote;
static ArpMode arpMode;
static bool leadOn;

static Voice lead, arp, bass, run;
static Drum drum;
static int drumTick;
static float tomHz;
static uint32_t ticks;

static bool has(uint16_t bits, int n) { return bits & (1 << n); }
static int chordTone(int i) { return CHORD_TONES[chord.kind][i]; }
static int keyNote() { return track->base + key; }

template <typename T, size_t N>
static int countOf(const T (&list)[N])           // up to the first 0
{
  size_t n = 0;
  while (n < N && list[n])
    n++;
  return n;
}

static float levelOf(const Range &r)
{
  return space::smooth(constrain((energy - r.low) / (r.high - r.low), 0.0f, 1.0f));
}

static float bends(float Bend::*what)            // the sum over the effects
{
  float sum = 0;
  for (int i = 0; i < BENDS; i++)
    sum += BEND[i].*what * bent[i];
  return sum;
}

static float stepSeconds()
{
  float bpm = track->bpmLow + (track->bpmHigh - track->bpmLow) * intensity;
  for (int i = 0; i < BENDS; i++)
    bpm *= 1 + (BEND[i].tempo - 1) * bent[i];
  return 15 / bpm;
}

static void play(Voice &v, int midi, float seconds, float level)
{
  const int n = max(1, (int)(seconds / TICK_S));
  v = {noteHz(midi), n, n, level};
}

// The notes a chord is run through: its tones, and the lower ones an octave up, in order.
static int runNote(int i)
{
  if (chord.kind == ADD9)                        // 0 4 7 12 14 16 19: its 9th is above the octave
  {
    static constexpr uint8_t NOTES[] = {0, 4, 7, 12, 14, 16, 19};
    return NOTES[i];
  }
  return i < 4 ? chordTone(i) : 12 + chordTone(i - 4);
}
static constexpr int RUN_NOTES = 7;

static void newSection()
{
  const int pool = energy > 0.55f ? track->count : track->calm;
  const Chord *next;
  do
    next = track->progressions[random(pool)];
  while (next == progression);
  progression = next;
  if (bar > 0 && chance() < 0.4f)
    key = KEYS[random(sizeof(KEYS))];
  arpMode   = track->arpModes[random(countOf(track->arpModes))];
  bassStyle = random(countOf(track->bass));
  kickStyle = random(max(1, countOf(track->kick)));
  leadStyle = random(countOf(track->lead));
  leadNote  = keyNote() + 36 + track->leadOctave;
}

static void playBass(float stepS)
{
  if (energy < track->bassFrom || !has(track->bass[bassStyle], step))
    return;
  const int octave = has(track->bassOctave, step) && chance() < track->bassOctaveChance ? 12 : 0;
  play(bass, keyNote() + chord.root + 12 + octave, stepS * track->bassLength, step % 4 ? 0.75f : 1);
}

static void playArp(float stepS)
{
  const int grid = energy > track->arpDenseAt ? track->arpGridHigh : track->arpGridLow;
  if (step % grid || (step % 4 && chance() > track->arpChance + 0.45f * energy))
    return;
  const int k = arpCount++;
  int i = k % RUN_NOTES;
  if (arpMode == UP_DOWN)
  {
    i = k % (2 * RUN_NOTES - 2);
    i = i < RUN_NOTES ? i : 2 * RUN_NOTES - 2 - i;
  }
  else if (arpMode == SKIP)
    i = k * 3 % RUN_NOTES;
  else if (arpMode == RANDOM)
    i = random(RUN_NOTES);
  play(arp, keyNote() + chord.root + 24 + track->arpOctave + runNote(i), stepS * grid * track->arpLength, step % 4 ? 0.75f : 1);
}

// A short random walk: mostly to one of the nearest notes of the chord, or off the beat, of the scale.
static int nextLeadNote(bool strong)
{
  uint16_t chordNotes = 0;
  for (int i = 0; i < 4; i++)
    chordNotes |= 1 << (chord.root + chordTone(i)) % 12;
  const uint16_t allowed = strong ? chordNotes : chordNotes | track->scale;
  const bool stay = chance() < 0.3f;
  const float u = chance();
  int want = u * u * 4;                          // which of the nearest: 0..3
  const int low = 24 + track->leadOctave, from = leadNote - keyNote();
  int last = low;
  for (int away = stay ? 0 : 1; away <= 30; away++)
    for (int side = -1; side <= (away ? 1 : -1); side += 2)
    {
      const int n = from + side * away;
      if (n < low || n > low + 17 || !has(allowed, n % 12))
        continue;
      last = n;
      if (want-- == 0)
        return keyNote() + n;
    }
  return keyNote() + last;
}

static void playLead(float stepS)
{
  const uint16_t rhythm = track->lead[leadStyle];
  if (step == 0 && section % 2 == 0)
    leadOn = chance() < 0.7f;
  if (!leadOn || !has(rhythm, step) || chance() < 0.12f)
    return;
  leadNote = nextLeadNote(step % 4 == 0 && chance() < 0.6f);
  int next = step + 1;
  while (next < 16 && !has(rhythm, next))
    next++;
  play(lead, leadNote, min(next - step, 6) * stepS * track->leadLength, 1);
}

// One drum per step: where the web game has several at once, the one that matters most.
static void playDrums()
{
  const float e = energy;
  const Track &t = *track;
  const auto hit = [](Drum d) { drum = d; drumTick = 0; };
  uint16_t kicks = e > t.driveAt ? t.kickDrive : t.kick[kickStyle];
  if (e > t.driveAt - 0.12f)
    kicks |= steps(8);
  const bool fill = section == 7 && e > 0.4f && step >= 8 && (step % 2 == 0 || e > 0.7f);

  if (fill || (section == 3 && e > 0.55f && (step == 13 || step == 15)))
  {
    static constexpr uint8_t TOMS[] = {240, 200, 170, 150, 130, 110, 100, 90};
    tomHz = 2 * TOMS[step - 8];                  // an octave up, as a buzzer has little below that
    hit(Drum::Tom);
  }
  else if (has(kicks, step) || (e > t.driveAt && step >= 6 && step % 4 == 2 && chance() < 0.15f + 0.4f * (e - t.driveAt)))
    hit(Drum::Kick);
  else if ((e > t.clapAt && step % 8 == 4) || (e > t.snareAt + 0.05f && (step == 7 || step == 9 || step == 15) && chance() < 0.3f))
    hit(Drum::Clap);
  else if (e > 0.3f && (step == 3 || step == 11) && chance() < 0.5f)
    hit(Drum::Rim);
  else if (e > t.hatDenseAt || (e > t.hatMidAt && step % 2 == 0) || (e > 0.2f && step % 4 == 2))
    hit(Drum::Hat);
}

static void playRun(float stepS)                 // two octaves up the chord as a boost starts
{
  if (runStep >= RUN_STEPS)
    return;
  const int i = runStep++ * 2 * RUN_NOTES / RUN_STEPS;
  play(run, keyNote() + chord.root + 36 + runNote(i % RUN_NOTES) + 12 * (i / RUN_NOTES), stepS, 1);
}

static void playStep(float stepS)
{
  if (step == 0)
  {
    section = bar % 8;
    if (section == 0)
      newSection();
    chord = progression[bar % 4];
    bar++;
  }
  playRun(stepS);
  playBass(stepS);
  if (energy > track->arpIn.low)
    playArp(stepS);
  if (energy > track->drumsIn.low)
    playDrums();
  if (energy > track->leadIn.low)
    playLead(stepS);
  step = (step + 1) % 16;
}

// ============================ Mixing ============================

static SoundOut drumOut()
{
  const int t = drumTick++;
  const float loud = DRUM_DUTY * levelOf(track->drumsIn);
  float hz = 0;
  int length = 1;
  switch (drum)
  {
    case Drum::Kick: length = 4; hz = 330 - 75 * t; break;
    case Drum::Tom:  length = 5; hz = tomHz * (1 - 0.09f * t); break;
    case Drum::Clap: length = 4; hz = noisy(1900); break;
    case Drum::Hat:  hz = noisy(6500); break;
    default:         hz = 820; break;            // Rim
  }
  if (drumTick >= length)
    drum = Drum::None;
  return {(uint16_t)hz, (uint16_t)(drum == Drum::Hat ? loud / 2 : loud)};
}

static SoundOut mix()
{
  ticks++;
  if (drum != Drum::None)
    return drumOut();

  // Those that are sounding take turns, two ticks each.
  Voice *const voices[] = {&run, &lead, &arp, &bass};
  const float loud[] = {RUN_DUTY,
                        LEAD_DUTY * (levelOf(track->leadIn) + bends(&Bend::lead)),
                        ARP_DUTY * (levelOf(track->arpIn) + bends(&Bend::arp)),
                        BASS_DUTY * (levelOf(track->bassIn) + bends(&Bend::bass))};
  int on[4], count = 0;
  for (int i = 0; i < 4; i++)
    if (voices[i]->ticks > 0 && loud[i] > 4)
      on[count++] = i;
  SoundOut out;
  if (count)
  {
    const int i = on[ticks / 2 % count];
    const Voice &v = *voices[i];
    const float fade = 0.4f + 0.6f * v.ticks / v.total;
    out = {(uint16_t)(v.hz * (i == 0 ? 1 : pitch)), (uint16_t)(loud[i] * v.level * fade)};
  }
  else                                           // nothing else: the chord, softly, a note at a time
    out = {(uint16_t)(noteHz(keyNote() + 24 + chord.root + chordTone(ticks / 3 % 4)) * pitch),
           (uint16_t)(PAD_DUTY * (1 - 0.45f * energy + bends(&Bend::pad)))};
  for (Voice *v : voices)
    v->ticks--;
  return out;
}

// ============================ The timer ============================

template <size_t N>
static const Track *another(const Track (&list)[N], const Track *last)
{
  const Track *next;
  do
    next = &list[random(N)];
  while (next == last);
  return next;
}

static void startScene(SpaceScene s)
{
  static const Track *lastGlider = nullptr, *lastBlaster = nullptr;
  scene = s;
  switch (s)
  {
    case SpaceScene::Glider:    track = lastGlider = another(GLIDER_TRACKS, lastGlider); break;
    case SpaceScene::Blaster: track = lastBlaster = lastBlaster ? another(BLASTER_TRACKS, lastBlaster) : BLASTER_TRACKS; break;
    case SpaceScene::Menu:    track = &IGNITION; break;
    default:                   track = &REQUIEM; break;
  }
  step = bar = section = key = arpCount = 0;
  stepIn = 0;
  intensity = energy = wantedIntensity;
  progression = nullptr;
  chord = track->progressions[0][0];
  leadOn = true;
  for (float &b : bent)
    b = 0;
  pitch = 1;
  runStep = RUN_STEPS;
  wasBoosting = false;
  lead.ticks = arp.ticks = bass.ticks = run.ticks = 0;
  drum = Drum::None;
}

static void ease()                               // towards what the game asks for
{
  const float to = wantedIntensity;
  intensity += (to - intensity) * TICK_S / (to > intensity ? 1.5f : 4);
  const uint8_t on = effectsOn;
  for (int i = 0; i < BENDS; i++)
    bent[i] += (has(on, i) - bent[i]) * TICK_S / 0.2f;
  energy = constrain(intensity + bends(&Bend::energy), 0.0f, 1.0f);
  const float bend = bends(&Bend::pitch);
  pitch = bend > -0.02f ? 1 : powf(2, bend / 12);
  if (has(on, BEND_BOOST) && !wasBoosting)
    runStep = 0;
  wasBoosting = has(on, BEND_BOOST);
}

static SoundOut tick()
{
  const SpaceEvent e = wantedSound;
  if (e != SpaceEvent::None)
  {
    wantedSound = SpaceEvent::None;
    startSound(e);
  }
  if (paused)
    return {0, 0};
  if (scene != wantedScene)
    startScene(wantedScene);

  SoundOut out = {0, 0};
  if (scene != SpaceScene::None)
  {
    ease();
    stepIn -= TICK_S;
    if (stepIn <= 0)
    {
      const float stepS = stepSeconds();
      stepIn += stepS;
      playStep(stepS);
    }
    out = mix();                                 // goes on under a sound effect, unheard
  }
  return part->ticks ? soundTick() : out;
}

// ============================ For the page ============================

void spaceMusicPlay(SpaceScene s)
{
  if (wantedScene != s)
    effectsOn = 0;
  if (s == SpaceScene::Menu)
    wantedIntensity = 0.6f;
  else if (s == SpaceScene::Over)
    wantedIntensity = 0.3f;
  else if (wantedScene != s)
    wantedIntensity = s == SpaceScene::Glider ? 0.55f : 0.3f;
  wantedScene = s;
  paused = false;
  soundSource(tick);
}

void spaceMusicPause() { paused = true; }

void spaceMusicStop()
{
  soundSource(nullptr);                          // from here on the timer leaves everything alone
  wantedScene = scene = SpaceScene::None;
  wantedSound = SpaceEvent::None;
  part = PARTS;
}

void spaceMusicFollow(float intensity, uint8_t bends)
{
  wantedIntensity = intensity;
  effectsOn = bends;
}

void spaceSound(SpaceEvent e, float coins)
{
  if (e == SpaceEvent::Coin)
    coinProgress = coins;
  if (e >= wantedSound)
    wantedSound = e;
}
