// The music and sounds of Glider and Box Blaster, an 8-bit version of the web games' (ui/pages/games/space_music).
// The music is composed as it plays. The buzzer plays one note at a time, so the lead, arpeggio and bass take very quick
// turns, drums cut in at the start of a step, and a sound effect takes over while it lasts.
const { spaceMusicPlay, spaceMusicPause, spaceMusicStop, spaceMusicFollow, spaceSound } = (() => {
  const TICK_S = SOUND_TICK_MS / 1000;
  const LEAD_DUTY = 110, ARP_DUTY = 60, BASS_DUTY = 150, PAD_DUTY = 24, DRUM_DUTY = 160, RUN_DUTY = 130;
  const chance = Math.random, pick = list => list[Math.floor(Math.random() * list.length)];
  const noteHz = midi => 440 * 2 ** ((midi - 69) / 12);

  // What the game asks for. scene: null = sounds only.
  const wanted = { scene: null, intensity: 0, effects: [], coins: 0 };
  let paused = false;

  // ---- sound effects: [from, to, ticks], a glide from one pitch to another, or noise around it. 0 = silence.
  const hold = (hz, ticks) => [hz, hz, ticks], glide = (from, to, ticks) => [from, to, ticks];
  const noise = (from, to, ticks) => [from, to, ticks, true];
  const SOUNDS = {
    Shot: [glide(1300, 650, 5)], RapidShot: [glide(1300, 800, 4)], Pop: [glide(2200, 1000, 6)], EnemyShot: [glide(520, 120, 16)],
    SmallRock: [noise(1500, 300, 12)], BigRock: [noise(1300, 180, 24)],
    Coin: [hold(988, 8), hold(1482, 14)],             // climbs with wanted.coins
    Thaw: [noise(3200, 3200, 4), hold(0, 5), noise(4400, 4400, 5), glide(1500, 800, 14)],
    Freeze: [hold(3136, 4), hold(2637, 4), hold(2093, 4), hold(1568, 4), glide(1319, 1280, 20)],
    Boost: [glide(150, 80, 4), glide(110, 880, 34)],
    Warning: [glide(880, 840, 26), hold(0, 14), glide(880, 840, 26)],
    GotShield: [hold(523, 9), hold(784, 9), hold(1047, 9), hold(1568, 22)],
    GotRapid: [hold(659, 6), hold(784, 6), hold(988, 6), hold(1319, 6), hold(1568, 16)],
    GotRepel: [glide(220, 1100, 23), hold(740, 10), hold(1109, 24)],
    GotLife: [hold(523, 11), hold(659, 11), hold(784, 11), hold(1047, 11), hold(1319, 30)],
    AmmoUp: [hold(659, 8), hold(831, 8), hold(988, 8), hold(1319, 8), hold(1661, 22)],
    Blast: [noise(1600, 160, 48)],
    Saved: [noise(2500, 200, 15), hold(392, 9), hold(587, 9), hold(784, 9), hold(1175, 25)],
    Launch: [noise(200, 1200, 45)],
    RoundStart: [noise(250, 1200, 16), hold(392, 9), hold(587, 9), hold(784, 9), hold(1175, 22)],
    Destroyed: [noise(1500, 500, 45), glide(500, 100, 50), noise(500, 100, 45)],
  };
  // Shots, explosions and the launch are soft, and fade out: at full loudness they are harsh. Duty to start with.
  const SOFT = { Shot: 100, RapidShot: 100, SmallRock: 115, Launch: 115, RoundStart: 115, BigRock: 140, Blast: 170, Destroyed: 170 };
  let parts = [], partTick = 0, playing = 0, soundLeft = 0, soundLength = 0;   // the last two in ticks, of all parts
  const noisy = hz => hz * (0.5 + chance());

  function spaceSound(e, coins = 0) {
    if (!e || (parts.length && e < playing)) return;  // a less important sound doesn't cut off this one
    if (SPACE_EVENTS[e] === "Coin") wanted.coins = coins;
    playing = e;
    partTick = 0;
    parts = [...SOUNDS[SPACE_EVENTS[e]]];
    soundLeft = soundLength = parts.reduce((sum, p) => sum + p[2], 0);
  }
  function soundTick() {
    const [from, to, length, isNoise] = parts[0];
    let hz = from === to ? from : from * (to / from) ** (partTick / length);
    if (isNoise) hz = noisy(hz);
    if (SPACE_EVENTS[playing] === "Coin") hz *= 2 ** wanted.coins;
    const soft = SOFT[SPACE_EVENTS[playing]], duty = soft ? soft * soundLeft / soundLength : SOUND_LOUD;
    soundLeft--;
    if (++partTick >= length) { parts.shift(); partTick = 0; }
    return { hz, duty };
  }

  // ---- the composer
  // How each effect bends the music: tempo, pitch in semitones, intensity, and layers it lifts or drops.
  const NO_BEND = { tempo: 1, pitch: 0, energy: 0, pad: 0, bass: 0, arp: 0, lead: 0 };
  const BEND = {
    boost: { ...NO_BEND, tempo: 1.03 }, shield: { ...NO_BEND, energy: 0.05, pad: 0.25 },
    rapid: { ...NO_BEND, tempo: 1.12, energy: 0.15, arp: 0.3 }, repel: { ...NO_BEND, tempo: 0.97, pitch: -5, energy: 0.1, bass: 0.4 },
    freeze: { ...NO_BEND, tempo: 0.85, pitch: -2, energy: -0.3, lead: -0.8 },
  };
  const KEYS = [0, -2, 3, 5, -5];                     // shifts a section may move to
  const RUN_STEPS = 12;                               // the run up the chord that starts a boost
  const last = {};                                    // the track that each game had last
  let m = { scene: null };          // m: everything about the music playing now

  function startScene(scene) {
    let track = scene === "menu" ? SPACE_TUNES.ignition : SPACE_TUNES.requiem;
    const list = SPACE_TUNES[scene];                // for a game. Box Blaster's first round always gets its main theme
    if (list) track = last[scene] = scene === "blaster" && !last.blaster ? list[0] : pick(list.filter(t => t !== last[scene]));
    m = {
      scene, track, step: 0, bar: 0, section: 0, stepIn: 0, intensity: wanted.intensity, energy: wanted.intensity,
      bent: { boost: 0, shield: 0, rapid: 0, repel: 0, freeze: 0 }, pitch: 1, wasBoosting: false, runStep: RUN_STEPS,
      progression: null, chord: track.progressions[0][0], key: 0, arpCount: 0, leadOn: true, ticks: 0,
      voices: {}, drum: null, drumTick: 0, tomHz: 0,
    };
  }

  const keyNote = () => m.track.base + m.key;
  const levelOf = ([low, high]) => { return space.smooth(constrain((m.energy - low) / (high - low), 0, 1)); };
  const bends = what => Object.keys(BEND).reduce((sum, e) => sum + BEND[e][what] * m.bent[e], 0);
  function stepSeconds() {
    const [low, high] = m.track.bpm;
    return 15 / Object.keys(BEND).reduce((bpm, e) => bpm * (1 + (BEND[e].tempo - 1) * m.bent[e]), low + (high - low) * m.intensity);
  }
  function play(name, midi, seconds, level) {
    const n = Math.max(1, Math.floor(seconds / TICK_S));
    m.voices[name] = { hz: noteHz(midi), ticks: n, total: n, level };
  }
  // The notes a chord is run through: its tones, and the lower ones an octave up, in order.
  const runNotes = () => [...m.chord.tones, ...m.chord.tones.slice(0, 3).map(t => t + 12)].sort((a, b) => a - b);

  function newSection() {
    const t = m.track, pool = m.energy > 0.55 ? t.progressions : t.progressions.slice(0, t.calm);
    m.progression = pick(pool.filter(p => p !== m.progression));
    if (m.bar > 0 && chance() < 0.4) m.key = pick(KEYS);
    m.arpMode = pick(t.arpModes);
    m.bass = pick(t.bass);
    m.kick = pick(t.kick);
    m.lead = pick(t.lead);
    m.leadNote = keyNote() + 36 + t.leadOctave;
  }

  function playBass(stepS) {
    const { track: t, step } = m;
    if (m.energy < t.bassFrom || !m.bass.includes(step)) return;
    const octave = t.bassOctave.includes(step) && chance() < t.bassOctaveChance ? 12 : 0;
    play("bass", keyNote() + m.chord.root + 12 + octave, stepS * t.bassLength, step % 4 ? 0.75 : 1);
  }

  function playArp(stepS) {
    const { track: t, step } = m, grid = m.energy > t.arpDenseAt ? t.arpGridHigh : t.arpGridLow;
    if (step % grid || (step % 4 && chance() > t.arpChance + 0.45 * m.energy)) return;
    const notes = runNotes(), n = notes.length, k = m.arpCount++;
    let i = k % n;
    if (m.arpMode === "updown") { i = k % (2 * n - 2); i = i < n ? i : 2 * n - 2 - i; }
    else if (m.arpMode === "skip") i = k * 3 % n;
    else if (m.arpMode === "random") i = Math.floor(chance() * n);
    play("arp", keyNote() + m.chord.root + 24 + t.arpOctave + notes[i], stepS * grid * t.arpLength, step % 4 ? 0.75 : 1);
  }

  // A short random walk: mostly to one of the nearest notes of the chord, or off the beat, of the scale.
  function nextLeadNote(strong) {
    const allowed = m.chord.tones.map(t => (m.chord.root + t) % 12);
    if (!strong) allowed.push(...m.track.scale);
    const low = keyNote() + 24 + m.track.leadOctave, stay = chance() < 0.3, options = [];
    for (let n = low; n <= low + 17; n++)
      if (allowed.includes((n - keyNote()) % 12) && (stay || n !== m.leadNote)) options.push(n);
    options.sort((a, b) => Math.abs(a - m.leadNote) - Math.abs(b - m.leadNote));
    return options[Math.floor(chance() ** 2 * Math.min(4, options.length))];
  }
  function playLead(stepS) {
    const { step, lead } = m;
    if (step === 0 && m.section % 2 === 0) m.leadOn = chance() < 0.7;
    if (!m.leadOn || !lead.includes(step) || chance() < 0.12) return;
    m.leadNote = nextLeadNote(step % 4 === 0 && chance() < 0.6);
    const next = lead.find(s => s > step) || 16;
    play("lead", m.leadNote, Math.min(next - step, 6) * stepS * m.track.leadLength, 1);
  }

  // One drum per step: where the web game has several at once, the one that matters most.
  function playDrums() {
    const { track: t, step, section, energy: e } = m;
    const hit = drum => { m.drum = drum; m.drumTick = 0; };
    const kicks = e > t.driveAt ? t.kickDrive : m.kick;
    const fill = section === 7 && e > 0.4 && step >= 8 && (step % 2 === 0 || e > 0.7);
    if (fill || (section === 3 && e > 0.55 && (step === 13 || step === 15))) {
      m.tomHz = 2 * [240, 200, 170, 150, 130, 110, 100, 90][step - 8];   // an octave up, as a buzzer has little below that
      hit("tom");
    }
    else if (kicks.includes(step) || (e > t.driveAt - 0.12 && step === 8) ||
      (e > t.driveAt && step >= 6 && step % 4 === 2 && chance() < 0.15 + 0.4 * (e - t.driveAt))) hit("kick");
    else if ((e > t.clapAt && step % 8 === 4) || (e > t.snareAt + 0.05 && [7, 9, 15].includes(step) && chance() < 0.3)) hit("clap");
    else if (e > 0.3 && (step === 3 || step === 11) && chance() < 0.5) hit("rim");
    else if (e > t.hatDenseAt || (e > t.hatMidAt && step % 2 === 0) || (e > 0.2 && step % 4 === 2)) hit("hat");
  }

  function playRun(stepS) {                           // two octaves up the chord as a boost starts
    if (m.runStep >= RUN_STEPS) return;
    const notes = runNotes(), n = notes.length, i = idiv(m.runStep++ * 2 * n, RUN_STEPS);
    play("run", keyNote() + m.chord.root + 36 + notes[i % n] + 12 * idiv(i, n), stepS, 1);
  }

  function playStep(stepS) {
    const t = m.track;
    if (m.step === 0) {
      m.section = m.bar % 8;
      if (m.section === 0) newSection();
      m.chord = m.progression[m.bar % 4];
      m.bar++;
    }
    playRun(stepS);
    playBass(stepS);
    if (m.energy > t.arpIn[0]) playArp(stepS);
    if (m.energy > t.drumsIn[0]) playDrums();
    if (m.energy > t.leadIn[0]) playLead(stepS);
    m.step = (m.step + 1) % 16;
  }

  // ---- mixing
  const DRUMS = {                                     // [ticks, Hz at tick t]
    kick: [4, t => 330 - 75 * t], tom: [5, t => m.tomHz * (1 - 0.09 * t)], clap: [4, () => noisy(1900)],
    hat: [1, () => noisy(6500)], rim: [1, () => 820],
  };
  function mix() {
    const t = m.track, ticks = ++m.ticks;
    if (m.drum) {
      const [length, hz] = DRUMS[m.drum], out = { hz: hz(m.drumTick), duty: DRUM_DUTY * levelOf(t.drumsIn) };
      if (++m.drumTick >= length) m.drum = null;
      return out;
    }
    // Those that are sounding take turns, two ticks each.
    const loud = {
      run: RUN_DUTY, lead: LEAD_DUTY * (levelOf(t.leadIn) + bends("lead")),
      arp: ARP_DUTY * (levelOf(t.arpIn) + bends("arp")), bass: BASS_DUTY * (levelOf(t.bassIn) + bends("bass")),
    };
    const on = Object.keys(loud).filter(n => m.voices[n] && m.voices[n].ticks > 0 && loud[n] > 4);
    let out;
    if (on.length) {
      const name = on[idiv(ticks, 2) % on.length], v = m.voices[name];
      out = { hz: v.hz * (name === "run" ? 1 : m.pitch), duty: loud[name] * v.level * (0.4 + 0.6 * v.ticks / v.total) };
    } else                                            // nothing else: the chord, softly, a note at a time
      out = { hz: noteHz(keyNote() + 24 + m.chord.root + m.chord.tones[idiv(ticks, 3) % 4]) * m.pitch,
        duty: PAD_DUTY * (1 - 0.45 * m.energy + bends("pad")) };
    for (const v of Object.values(m.voices)) v.ticks--;
    return out;
  }

  // ---- the timer
  function ease() {                                   // towards what the game asks for
    m.intensity += (wanted.intensity - m.intensity) * TICK_S / (wanted.intensity > m.intensity ? 1.5 : 4);
    for (const e in BEND) m.bent[e] += ((wanted.effects.includes(e) ? 1 : 0) - m.bent[e]) * TICK_S / 0.2;
    m.energy = constrain(m.intensity + bends("energy"), 0, 1);
    m.pitch = 2 ** (bends("pitch") / 12);
    const boosting = wanted.effects.includes("boost");
    if (boosting && !m.wasBoosting) m.runStep = 0;
    m.wasBoosting = boosting;
  }

  function tick() {
    if (paused) return { hz: 0, duty: 0 };
    if (m.scene !== wanted.scene) { if (wanted.scene) startScene(wanted.scene); else m = { scene: null }; }
    let out = { hz: 0, duty: 0 };
    if (m.scene) {
      ease();
      m.stepIn -= TICK_S;
      if (m.stepIn <= 0) { const stepS = stepSeconds(); m.stepIn += stepS; playStep(stepS); }
      out = mix();                                    // goes on under a sound effect, unheard
    }
    return parts.length ? soundTick() : out;
  }

  // ---- for the page. scene: "menu", "glider", "blaster", "over", or null for sounds only.
  function spaceMusicPlay(scene) {
    if (wanted.scene !== scene) wanted.effects = [];
    if (scene === "menu") wanted.intensity = 0.6;
    else if (scene === "over") wanted.intensity = 0.3;
    else if (wanted.scene !== scene) wanted.intensity = scene === "glider" ? 0.55 : 0.3;
    wanted.scene = scene;
    paused = false;
    soundSource(tick);
  }
  const spaceMusicPause = () => { paused = true; };
  function spaceMusicStop() {
    soundSource(null);
    wanted.scene = null;
    m = { scene: null };
    parts = [];
  }
  // Each step: how much is going on, 0..1, and the effects that are on. Those without a BEND change nothing.
  function spaceMusicFollow(intensity, effects = []) {
    wanted.intensity = intensity;
    wanted.effects = effects;
  }
  return { spaceMusicPlay, spaceMusicPause, spaceMusicStop, spaceMusicFollow, spaceSound };
})();
