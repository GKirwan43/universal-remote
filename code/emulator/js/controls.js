// The panel on the right, the keyboard and the on-screen buttons.
const $ = id => document.getElementById(id);
const simBoxes = [...document.querySelectorAll("[data-sim]")];   // checkboxes that set a field of `sim`

// Keep the panel in step when the device itself changes state (Wi-Fi page Connect/Disconnect).
function syncControls() {
  for (const box of simBoxes) box.checked = sim[box.dataset.sim];
  uiStatus.wifiBars = sim.wifiConnected ? 3 : 0;
}

const held = new Set();                               // buttons that are down right now
const buttonHeld = b => held.has(b);
function press(b) { held.add(b); presses.push(b); }

function bindControls() {
  syncControls();
  for (const box of simBoxes)
    box.addEventListener("input", () => { sim[box.dataset.sim] = box.checked; syncControls(); dirty = true; box.blur(); });
  $("chg").addEventListener("input", e => { uiStatus.charging = e.target.checked; dirty = true; e.target.blur(); });
  $("bat").addEventListener("input", e => { uiStatus.batteryPct = +e.target.value; dirty = true; });
  $("bat").addEventListener("change", e => e.target.blur());

  const keyMap = {
    ArrowUp: BTN.UP, ArrowDown: BTN.DOWN, ArrowLeft: BTN.LEFT, ArrowRight: BTN.RIGHT,
    Enter: BTN.CENTRE, Backspace: BTN.BACK, Escape: BTN.BACK,
  };
  addEventListener("keydown", e => {
    if (e.ctrlKey || e.metaKey || e.altKey || !(e.key in keyMap)) return;
    e.preventDefault();
    if (!e.repeat) press(keyMap[e.key]);              // the device doesn't repeat a held button either
  });
  addEventListener("keyup", e => held.delete(keyMap[e.key]));
  addEventListener("blur", () => held.clear());
  document.querySelectorAll("[data-btn]").forEach(el =>
    el.addEventListener("pointerdown", e => { e.preventDefault(); press(BTN[el.dataset.btn]); }));
  for (const type of ["pointerup", "pointercancel"]) addEventListener(type, () => held.clear());
}

function renderGroupList() {
  $("groupList").innerHTML = fakeHaGroups
    .map(g => `<li><span>${g.name}</span><span class="${g.on ? "on" : "off"}">${g.on ? "on" : "off"}</span></li>`).join("");
}

function renderLiveInfo() {
  document.body.classList.toggle("is-live", live);
  const yes = (on, what) => `${what}: <span class="${on ? "on" : "off"}">${on ? "set up" : "not set up"}</span>`;
  $("liveInfo").innerHTML = live
    ? `Live: real services, through the local server.<br>${yes(liveStatus.ha, "Home Assistant")}<br>` +
      `${yes(liveStatus.spotify, "Spotify")}<br>Set them up on the <a href="/settings" target="_blank">settings website</a>.`
    : "Simulated. For the real Home Assistant and Spotify, run <code>node server.js</code> in this folder " +
      "and open <code>http://127.0.0.1:8888</code>.";
}
