// Settings > Updates
const UPD_BAR_X = 8, UPD_BAR_W = SCREEN_W - 2 * UPD_BAR_X, UPD_BAR_H = 10;
const UPD_BAR_GAP = 5;                            // between the bar and the percentage
const UPD_NOTE_GAP = 7;                           // between the percentage and the note
// The three together are centred between the header's text and the bottom of the screen.
const UPD_BLOCK_H = UPD_BAR_H + UPD_BAR_GAP + FONT_INK_H + UPD_NOTE_GAP + FONT_INK_H;
const UPD_BAR_Y = idiv(HEADER_INK_END + SCREEN_H - UPD_BLOCK_H, 2);
const UPD_PCT_Y = UPD_BAR_Y + UPD_BAR_H + UPD_BAR_GAP, UPD_NOTE_Y = UPD_PCT_Y + FONT_INK_H + UPD_NOTE_GAP;
let updConfirming = false;                        // "Install?" is showing
const updRows = [
  { label: "Installed", value: fwVersion },
  { label: "Latest", value: updaterLatest },
  { label: "Status", value: () => updaterState() === "Available" ? "Update ready" : "Up to date" },
];

function drawUpdateProgress() {
  const pct = updaterProgress(), d = display;
  d.drawRoundRect(UPD_BAR_X, UPD_BAR_Y, UPD_BAR_W, UPD_BAR_H, 2, 1);
  d.fillRect(UPD_BAR_X + 2, UPD_BAR_Y + 2, idiv((UPD_BAR_W - 4) * pct, 100), UPD_BAR_H - 4, 1);
  printCentred(`${pct}%`, UPD_PCT_Y);
  printCentred("Keep it plugged in", UPD_NOTE_Y);
  animRequestFrameIn(200);
}

// There is no way out of the page: the device restarts when this is done.
const updating = () => updaterState() === "Installing";

const updatesPage = {
  name: "Updates",
  draw() {
    const s = updaterState();
    if (s !== "Available") updConfirming = false;
    if (s === "Idle" || s === "Checking") { loaderDraw(); animRequestFrame(); }
    else if (s === "UpToDate") infoDraw(updRows, "Check");
    else if (s === "Available" && updConfirming) modalBox(["Plug the remote in", "before installing."], "Install");
    else if (s === "Available") infoDraw(updRows, "Install");
    else if (s === "Installing") drawUpdateProgress();
    else if (s === "Failed") modalShow(updaterError(), true);
  },
  onButton(b) {
    if (b !== BTN.CENTRE) return;
    if (updaterState() === "UpToDate") updaterCheck();
    else if (updaterState() === "Available") {
      if (updConfirming) updaterInstall();
      updConfirming = !updConfirming;
    }
  },
  onBack() {
    if (updConfirming) { updConfirming = false; return true; }
    return updating();
  },
  soloTitle: () => updating() ? "Updating" : null,
  onEnter() { updConfirming = false; updaterCheck(); },
};
