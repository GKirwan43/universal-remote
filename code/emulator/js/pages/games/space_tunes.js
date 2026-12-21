// The tracks of Glider's and Box Blaster's music, with the web game's numbers (ui/pages/games/space_tunes).
const SPACE_TUNES = (() => {
  // A chord: semitones above the key's root, and the notes above that.
  const m7 = root => ({ root, tones: [0, 3, 7, 10] }), maj7 = root => ({ root, tones: [0, 4, 7, 11] });
  const add9 = root => ({ root, tones: [0, 4, 7, 14] }), dom = root => ({ root, tones: [0, 4, 7, 10] });
  const MINOR = [0, 3, 5, 7, 10], MAJOR = [0, 2, 4, 7, 9];
  const EIGHTHS = [0, 2, 4, 6, 8, 10, 12, 14], BEATS = [0, 4, 8, 12], NEVER = 9;

  // bpm: at no and full intensity. progressions: one chord per bar; those after `calm` are the tense ones.
  // ...In: the intensity where a layer starts to come in, and is fully in. Lists of steps are of a bar's sixteen.
  const ignition = {                                  // the start screen: bright, upbeat G major
    base: 43, bpm: [128, 128], calm: 3,
    progressions: [[maj7(0), m7(9), add9(5), add9(7)], [maj7(0), m7(4), add9(5), add9(7)], [add9(5), maj7(0), m7(2), add9(7)]],
    scale: MAJOR, bassIn: [0, 0.1], arpIn: [0, 0.1], drumsIn: [0, 0.2], leadIn: [0.2, 0.4],
    bass: [EIGHTHS, [0, 3, 4, 7, 8, 11, 12, 15]], bassFrom: 0, bassLength: 1.2, bassOctave: [2, 6, 10, 14], bassOctaveChance: 0.5,
    arpGridLow: 1, arpGridHigh: 1, arpDenseAt: 1, arpModes: ["up", "updown"], arpOctave: 0, arpLength: 1.1, arpChance: 0.75,
    kick: [BEATS], kickDrive: BEATS, driveAt: 0.35, clapAt: 0.2, snareAt: 0.3, hatMidAt: 0.3, hatDenseAt: 0.5,
    lead: [[0, 3, 6, 8, 11, 14], [0, 2, 4, 7, 10, 12], [3, 6, 10, 13]], leadOctave: 0, leadLength: 1,
  };
  const requiem = {                                   // the game-over screen: a slow, sad A minor. No drums.
    base: 33, bpm: [62, 62], calm: 3,
    progressions: [[m7(0), maj7(8), m7(5), dom(7)], [m7(0), m7(5), maj7(8), maj7(3)], [maj7(8), maj7(3), m7(5), m7(0)]],
    scale: MINOR, bassIn: [0, 0.1], arpIn: [0.05, 0.2], drumsIn: [8, 9], leadIn: [0.2, 0.3],
    bass: [[0]], bassFrom: 0, bassLength: 6, bassOctave: [], bassOctaveChance: 0,
    arpGridLow: 8, arpGridHigh: 8, arpDenseAt: 1, arpModes: ["updown", "up"], arpOctave: 12, arpLength: 0.7, arpChance: 0.5,
    kick: [[]], kickDrive: [], driveAt: NEVER, clapAt: NEVER, snareAt: NEVER, hatMidAt: NEVER, hatDenseAt: NEVER,
    lead: [[0], [0, 8], [6]], leadOctave: 12, leadLength: 1,
  };
  const drift = {                                     // a wide, floating D dorian
    base: 38, bpm: [104, 134], calm: 4,
    progressions: [[m7(0), maj7(8), maj7(3), add9(10)], [m7(0), m7(5), maj7(8), m7(7)], [m7(0), maj7(3), add9(10), add9(5)],
      [m7(5), m7(0), maj7(8), maj7(3)], [m7(0), maj7(8), m7(5), dom(7)], [m7(0), maj7(1), maj7(8), add9(10)]],
    scale: MINOR, bassIn: [0.02, 0.18], arpIn: [0.08, 0.3], drumsIn: [0.2, 0.4], leadIn: [0.5, 0.75],
    bass: [EIGHTHS, [0, 3, 6, 8, 11, 14]], bassFrom: 0.2, bassLength: 1.7, bassOctave: [6, 14], bassOctaveChance: 0.4,
    arpGridLow: 2, arpGridHigh: 1, arpDenseAt: 0.5, arpModes: ["up", "updown", "skip", "random"], arpOctave: 0, arpLength: 1.4, arpChance: 0.5,
    kick: [[0, 10], [0, 6, 10], [0, 3, 10, 13]], kickDrive: BEATS, driveAt: 0.5, clapAt: 0.3, snareAt: 0.5, hatMidAt: 0.45, hatDenseAt: 0.6,
    lead: [[0, 3, 6, 10], [0, 4, 8, 11], [0, 6, 8, 14], [2, 6, 10, 12], [0, 3, 8, 10, 12], [0, 2, 4, 8]], leadOctave: 0, leadLength: 1.15,
  };
  const neon = {                                      // bright A minor synthwave
    base: 33, bpm: [112, 146], calm: 4,
    progressions: [[m7(0), maj7(8), maj7(3), add9(10)], [m7(0), m7(5), maj7(8), dom(7)], [maj7(8), maj7(3), add9(10), m7(0)],
      [m7(0), add9(10), maj7(8), add9(10)], [m7(0), maj7(8), m7(5), dom(7)], [m7(0), m7(7), maj7(8), dom(7)]],
    scale: MINOR, bassIn: [0, 0.14], arpIn: [0, 0.18], drumsIn: [0.08, 0.28], leadIn: [0.4, 0.65],
    bass: [EIGHTHS, [0, 3, 4, 7, 8, 11, 12, 15], [0, 2, 3, 6, 8, 10, 11, 14]], bassFrom: 0, bassLength: 1.2, bassOctave: [2, 6, 10, 14], bassOctaveChance: 0.5,
    arpGridLow: 1, arpGridHigh: 1, arpDenseAt: 1, arpModes: ["up", "updown"], arpOctave: 0, arpLength: 1.1, arpChance: 0.75,
    kick: [BEATS], kickDrive: BEATS, driveAt: 0.35, clapAt: 0.2, snareAt: 0.35, hatMidAt: 0.3, hatDenseAt: 0.5,
    lead: [[0, 3, 6, 8, 11, 14], [0, 2, 4, 7, 10, 12], [3, 6, 10, 13], [0, 6, 8, 12, 14]], leadOctave: 0, leadLength: 1,
  };
  const orbital = {                                   // warm, hopeful F major with a breakbeat
    base: 41, bpm: [100, 130], calm: 4,
    progressions: [[maj7(0), m7(9), maj7(5), add9(7)], [maj7(0), m7(4), maj7(5), add9(7)], [maj7(0), add9(7), m7(9), maj7(5)],
      [m7(9), maj7(5), maj7(0), add9(7)], [maj7(0), maj7(5), m7(2), dom(7)], [m7(9), m7(2), dom(7), maj7(0)]],
    scale: MAJOR, bassIn: [0.02, 0.16], arpIn: [0, 0.22], drumsIn: [0.15, 0.35], leadIn: [0.4, 0.7],
    bass: [[0, 3, 6, 10, 12], [0, 4, 7, 10], [0, 3, 8, 11, 14]], bassFrom: 0.2, bassLength: 1.4, bassOctave: [6, 14], bassOctaveChance: 0.5,
    arpGridLow: 2, arpGridHigh: 1, arpDenseAt: 0.55, arpModes: ["updown", "up", "skip"], arpOctave: 12, arpLength: 1, arpChance: 0.55,
    kick: [[0, 7, 10], [0, 6, 10], [0, 10, 13]], kickDrive: [0, 6, 10], driveAt: 0.5, clapAt: 0.3, snareAt: 0.4, hatMidAt: 0.4, hatDenseAt: 0.6,
    lead: [[0, 3, 6, 10], [0, 4, 7, 11], [2, 5, 8, 12], [0, 6, 9, 14]], leadOctave: 0, leadLength: 0.9,
  };
  // Box Blaster's
  const hero = {                                      // the main theme, a bright D major
    base: 38, bpm: [112, 140], calm: 4,
    progressions: [[maj7(0), m7(9), add9(5), add9(7)], [maj7(0), add9(5), m7(9), add9(7)], [add9(5), maj7(0), m7(4), add9(7)],
      [maj7(0), m7(4), add9(5), add9(7)], [m7(9), add9(5), m7(2), dom(7)], [m7(9), m7(4), add9(5), dom(7)]],
    scale: MAJOR, bassIn: [0, 0.1], arpIn: [0, 0.1], drumsIn: [0, 0.2], leadIn: [0.15, 0.4],
    bass: [BEATS, [0, 3, 8, 11], [0, 2, 4, 8, 10, 12]], bassFrom: 0, bassLength: 1.4, bassOctave: [6, 14], bassOctaveChance: 0.4,
    arpGridLow: 2, arpGridHigh: 1, arpDenseAt: 0.5, arpModes: ["up", "updown"], arpOctave: 12, arpLength: 1.2, arpChance: 0.6,
    kick: [[0, 8], [0, 6, 10]], kickDrive: BEATS, driveAt: 0.4, clapAt: 0.25, snareAt: 0.4, hatMidAt: 0.35, hatDenseAt: 0.6,
    lead: [BEATS, [0, 3, 6, 8, 11], [0, 6, 8, 14], [0, 4, 6, 10]], leadOctave: 0, leadLength: 1.3,
  };
  const pulsar = {                                    // driving E minor with a galloping bass
    base: 40, bpm: [120, 152], calm: 4,
    progressions: [[m7(0), maj7(8), maj7(3), add9(10)], [m7(0), m7(5), maj7(8), dom(7)], [maj7(8), maj7(3), add9(10), m7(0)],
      [m7(0), maj7(3), m7(7), maj7(8)], [m7(0), maj7(1), dom(7), m7(0)], [m7(0), maj7(8), dom(7), dom(7)]],
    scale: MINOR, bassIn: [0, 0.12], arpIn: [0, 0.15], drumsIn: [0.05, 0.25], leadIn: [0.3, 0.55],
    bass: [[0, 3, 6, 8, 11, 14], [0, 2, 3, 6, 8, 10, 11, 14], [0, 4, 6, 8, 12, 14]], bassFrom: 0, bassLength: 1, bassOctave: [3, 7, 11, 15], bassOctaveChance: 0.45,
    arpGridLow: 1, arpGridHigh: 1, arpDenseAt: 1, arpModes: ["updown", "skip", "up"], arpOctave: 12, arpLength: 0.9, arpChance: 0.8,
    kick: [BEATS, [0, 4, 8, 11, 12]], kickDrive: BEATS, driveAt: 0.3, clapAt: 0.15, snareAt: 0.3, hatMidAt: 0.25, hatDenseAt: 0.45,
    lead: [[0, 3, 6, 10, 12], [0, 2, 6, 8, 11, 14], [3, 6, 9, 12], [0, 4, 7, 10, 14]], leadOctave: 0, leadLength: 0.9,
  };
  const afterburn = {                                 // dark, fast C minor with a breakbeat
    base: 36, bpm: [130, 162], calm: 4,
    progressions: [[m7(0), maj7(8), maj7(3), dom(10)], [m7(0), m7(5), maj7(8), dom(7)], [m7(0), maj7(3), m7(7), maj7(8)],
      [maj7(8), maj7(3), dom(10), m7(0)], [m7(0), maj7(1), dom(7), m7(0)], [m7(0), m7(5), dom(7), dom(7)]],
    scale: MINOR, bassIn: [0, 0.1], arpIn: [0, 0.12], drumsIn: [0.05, 0.2], leadIn: [0.35, 0.6],
    bass: [[0, 1, 3, 4, 6, 8, 9, 11, 12, 14], [0, 2, 3, 4, 6, 8, 10, 11, 12, 14, 15]], bassFrom: 0, bassLength: 0.8, bassOctave: [3, 7, 11], bassOctaveChance: 0.35,
    arpGridLow: 1, arpGridHigh: 1, arpDenseAt: 1, arpModes: ["random", "skip", "updown"], arpOctave: 12, arpLength: 0.7, arpChance: 0.85,
    kick: [[0, 3, 8, 11], [0, 4, 8, 14]], kickDrive: [0, 4, 8, 10, 12], driveAt: 0.25, clapAt: 0.1, snareAt: 0.2, hatMidAt: 0.2, hatDenseAt: 0.4,
    lead: [[0, 2, 3, 6, 8, 11, 14], [0, 3, 4, 7, 10, 12], [2, 5, 8, 10, 13], [0, 6, 7, 10, 14]], leadOctave: 0, leadLength: 0.8,
  };
  return { ignition, requiem, glider: [drift, neon, orbital], blaster: [hero, pulsar, afterburn] };
})();
