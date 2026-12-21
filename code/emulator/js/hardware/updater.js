// Stands in for net/updater: always simulated, also in live mode.
const FW_VERSION = "0.1.0", BOARD_NAME = "Emulator";
const UPDATE_CHECK_MS = 1200, UPDATE_INSTALL_MS = 6000;
const update = { state: "Idle", at: 0, latest: "", installed: FW_VERSION };

const fwVersion = () => update.installed;
const updaterBusy = () => ["Checking", "Installing", "Installed"].includes(updaterState());
const updaterLatest = () => updaterState() === "Checking" ? "" : update.latest;
const updaterError = () => updaterState() !== "Failed" ? "" : sim.wifiConnected ? "Couldn't reach GitHub." : "No Wi-Fi.";
const updaterProgress = () => Math.min(100, idiv((millis() - update.at) * 100, UPDATE_INSTALL_MS));

function updaterState() {
  const u = update, took = millis() - u.at;
  if (u.state === "Checking" && took >= UPDATE_CHECK_MS) {
    u.latest = sim.updateDown ? "" : sim.updateAvailable ? "0.2.0" : u.installed;
    u.state = sim.updateDown ? "Failed" : u.latest !== u.installed ? "Available" : "UpToDate";
  } else if (u.state === "Installing" && took >= UPDATE_INSTALL_MS) {
    u.state = sim.updateDown ? "Failed" : "Installed";
    if (u.state === "Installed") restartDevice();
  }
  return u.state;
}
function updaterStart(state) { update.state = sim.wifiConnected ? state : "Failed"; update.at = millis(); }
function updaterCheck() { if (!updaterBusy()) { update.latest = ""; updaterStart("Checking"); } }
function updaterInstall() { if (updaterState() === "Available") updaterStart("Installing"); }

// Called once when starting up: runs the new version if one was installed, and says how that went.
function updaterBootMessage() {
  const u = update, wanted = u.state === "Installed" ? u.latest : "";
  u.state = "Idle";
  if (!wanted) return "";
  if (!sim.updateUndone) u.installed = wanted;
  return u.installed === wanted ? `Updated to ${wanted}.` : `The update failed. Still on ${u.installed}.`;
}
