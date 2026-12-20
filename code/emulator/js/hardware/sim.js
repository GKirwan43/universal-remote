// Simulated hardware: Wi-Fi, saved settings, buzzer. The panel on the right changes `sim`.
const sim = {
  setupDone: true, wifiConnected: true, haConfigured: true, haDown: false,
  spotifyConfigured: true, spotifyDown: false, spotifyIdle: false, spotifyDj: false, spotifyNoResume: false,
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
const BEST_SNAKE = "snake_best", BEST_FLAPPY = "flappy_best";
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
