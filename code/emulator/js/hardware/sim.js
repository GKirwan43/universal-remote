// Simulated hardware: Wi-Fi, saved settings, buzzer. The panel on the right changes `sim`.
const sim = {
  setupDone: true, wifiConnected: true, haConfigured: true, haDown: false,
  spotifyConfigured: true, spotifyDown: false, spotifyIdle: false, spotifyDj: false, spotifyNoResume: false,
  updateAvailable: true, updateDown: false, updateUndone: false,
  ssid: "HomeWiFi", ip: "192.168.1.42", mac: "A1:B2:C3:D4:E5:F6",
  apSsid: "Universal Remote",
};
const uiStatus = { wifiBars: 3, batteryPct: 80, charging: false };

const wifiConnected = () => sim.wifiConnected;
const wifiSsid = () => sim.ssid;
const wifiIp = () => sim.ip;
const wifiMac = () => sim.mac;
const wifiApSsid = () => sim.apSsid;
const wifiDisconnect = () => { sim.wifiConnected = false; syncControls(); };
const wifiReconnect = () => { sim.wifiConnected = true; syncControls(); };
const storeSetupDone = () => sim.setupDone;
// Best scores: kept in the browser, if it allows that.
const BEST_SNAKE = "snake_best", BEST_FLAPPY = "flappy_best", BEST_GLIDER = "glider_best", BEST_BLASTER = "blaster_best";
const storeGetBest = game => { try { return +localStorage.getItem(game) || 0; } catch (e) { return 0; } };
const storeSetBest = (game, n) => { try { localStorage.setItem(game, n); } catch (e) { /* not kept */ } };

// Buzzer: a square wave through Web Audio (starts once the page has had a key press / click).
let audio = null;
function soundTone(hz, ms) {
  try {
    audio = audio || new AudioContext();
    const o = audio.createOscillator(), g = audio.createGain();
    o.type = "square"; o.frequency.value = hz; g.gain.value = 0.04;
    o.connect(g); g.connect(audio.destination);
    o.start(); o.stop(audio.currentTime + ms / 1000);
  } catch (e) { /* no audio: fine */ }
}

// Something that makes up what to play as it goes (soundSource in drivers/sound): asked for the next
// SOUND_TICK_MS a little ahead of time, and played on one square wave, like the buzzer.
const SOUND_TICK_MS = 8, SOUND_LOUD = 512;
const playSource = { fn: null, timer: 0, osc: null, gain: null, at: 0 };

function soundSource(fn) {
  const s = playSource;
  if (fn === s.fn) return;
  s.fn = fn;
  clearInterval(s.timer);
  if (s.osc) { s.osc.stop(); s.osc = null; }
  if (!fn) return;
  try {
    audio = audio || new AudioContext();
    s.osc = audio.createOscillator(); s.gain = audio.createGain();
    s.osc.type = "square"; s.gain.gain.value = 0;
    s.osc.connect(s.gain); s.gain.connect(audio.destination);
    s.osc.start();
    s.timer = setInterval(fillSource, 15);
  } catch (e) { /* no audio: fine */ }
}
function fillSource() {
  const s = playSource, AHEAD = 0.05;
  if (audio.state !== "running") return;
  if (s.at < audio.currentTime) s.at = audio.currentTime + 0.005;      // fell behind: carry on from now
  for (; s.at < audio.currentTime + AHEAD; s.at += SOUND_TICK_MS / 1000) {
    const { hz, duty } = s.fn();
    if (hz) s.osc.frequency.setValueAtTime(hz, s.at);
    s.gain.gain.setValueAtTime(hz ? 0.05 * Math.sin(Math.PI * duty / 1024) : 0, s.at);   // how loud a pulse that wide is
  }
}
