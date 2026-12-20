// Home Assistant
const haPage = (() => {
  let job = "None", waiting = false, loadPending = false;
  let groups = [], rows = [], allIds = "";
  const list = makeList(null, 0);

  function load() {
    const why = !haConfigured() ? "Home Assistant not set up. Set it up in the web app." : !wifiConnected() ? "No Wi-Fi." : null;
    waiting = !!why;                                  // goes as soon as it can (see poll)
    if (waiting) { modalShow(why, true); return; }
    modalClear();
    job = "Loading";
    loadPending = !haGroupsStart();
  }

  function loaded() {
    groups = haGroups();
    if (!groups.length) { modalShow("No groups in Home Assistant. Make one under Settings > Helpers.", true); return; }
    rows = [{ label: "All" }, ...groups.map(g => ({ label: g.name }))];
    allIds = groups.map(g => g.id).join(",");
    list.items = rows; list.count = rows.length;
    listReset(list);
  }

  function toggleSelected() {
    const ids = list.sel === 0 ? allIds : groups[list.sel - 1].id;
    if (!wifiConnected()) modalShow("No Wi-Fi.");
    else if (haToggleStart(ids)) job = "Toggling";
  }

  function poll() {
    if (waiting) { load(); animRequestFrameIn(waiting ? 1000 : 0); return; }
    if (job === "None") return;
    const s = haJobState();
    if (s === "Busy") { animRequestFrame(); return; }
    const was = job;
    job = "None";
    if (was === "Loading" && loadPending) { load(); animRequestFrame(); }
    else if (s === "Failed") {
      modalShow(haJobError(), was === "Loading");     // nothing to show without the groups
      if (was === "Toggling") soundTone(220, 150);
    }
    else if (was === "Loading") loaded();
    else soundTone(1760, 40);
  }

  return {
    name: "Home Assistant",
    draw() {
      poll();
      if (job !== "None") loaderDraw("Loading...");
      else listDraw(list);
    },
    onButton(b) {
      if (job !== "None") return;
      if (b === BTN.CENTRE) toggleSelected(); else listHandle(list, b);
    },
    onEnter() {
      job = "None";                                   // an answer still on its way from last time is ignored
      list.count = 0;
      load();
    },
  };
})();
