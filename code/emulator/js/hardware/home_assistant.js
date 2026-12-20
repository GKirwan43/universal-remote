// Home Assistant client (net/ha_client). Live: server.js talks to it. Offline: a few fake groups.
// Requests take a moment, so the loader is visible.
const HA_LOAD_MS = 700, HA_TOGGLE_MS = 500;
const fakeHaGroups = [
  { id: "light.living_room", name: "Living Room", on: true },
  { id: "light.bedroom",     name: "Bedroom",     on: false },
  { id: "light.kitchen",     name: "Kitchen",     on: false },
  { id: "light.office",      name: "Office",      on: true },
  { id: "light.hallway",     name: "Hallway",     on: false },
  { id: "light.garden",      name: "Garden",      on: false },
];
const haClient = { state: "Idle", error: "", groups: [] };

const fakeHa = (ms, answer) => new Promise((resolve, reject) => setTimeout(() =>
  sim.haDown ? reject(new Error("Can't reach Home Assistant.")) : resolve(answer()), ms));

function fakeHaToggle(ids) {
  const sel = fakeHaGroups.filter(g => ids.split(",").includes(g.id));
  const target = !sel.some(g => g.on);                // any on -> all off, otherwise all on
  sel.forEach(g => g.on = target);
  renderGroupList();
}

function haStart(request) {
  if (haClient.state === "Busy") return false;
  haClient.state = "Busy";
  request().then(() => { haClient.state = "Done"; }, e => { haClient.error = e.message; haClient.state = "Failed"; });
  return true;
}

const haConfigured = () => live ? liveStatus.ha : sim.haConfigured;
const haGroupsStart = () => haStart(async () => {
  haClient.groups = live ? (await postJson("/emu/ha/groups")).groups
    : await fakeHa(HA_LOAD_MS, () => [...fakeHaGroups].sort((a, b) => a.name.localeCompare(b.name)));
});
const haToggleStart = ids => haStart(() =>
  live ? postJson("/emu/ha/toggle", { ids }) : fakeHa(HA_TOGGLE_MS, () => fakeHaToggle(ids)));
const haJobState = () => haClient.state;
const haGroups = () => haClient.groups;
const haJobError = () => haClient.error;
