// Live mode: served by server.js, which talks to the real Home Assistant and Spotify with what
// was saved on its settings website. Opened as a file, everything stays simulated.
let live = false;
const liveStatus = { ha: false, spotify: false };

async function postJson(path, data = {}) {
  const r = await fetch(path, { method: "POST", body: new URLSearchParams(data) })
    .catch(() => { throw new Error("Can't reach the emulator server. Is node server.js running?"); });
  const j = await r.json();
  if (!j.ok) throw new Error(j.error || "Something went wrong.");
  return j;
}

// Which services are set up on the settings website (it can change while the emulator runs).
async function pollLiveStatus() {
  try {
    const { ha, spotify } = await (await fetch("/emu/status")).json();
    live = true;
    Object.assign(liveStatus, { ha, spotify });
  } catch (e) { /* not served by server.js, or it stopped */ }
  renderLiveInfo();
}
