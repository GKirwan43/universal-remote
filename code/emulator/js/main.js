// The main loop (main.cpp).
const FRAME_MS = 33;
let lastFrame = 0, dirty = true;
const presses = [];

function loop() {
  if (uiPage() === setupPage && storeSetupDone()) { uiSetRoot(menuPage); dirty = true; }
  if (uiPage() !== setupPage && !storeSetupDone()) { uiSetRoot(setupPage); dirty = true; }   // emulator only: un-finish setup

  if (presses.length) { uiHandle(presses.shift()); dirty = true; }
  if (animFrameActive() && millis() - lastFrame >= FRAME_MS) dirty = true;
  if (animWakeDue()) dirty = true;    // a page asked to be redrawn later (a clock, a network poll)

  if (dirty) { dirty = false; uiRender(); lastFrame = millis(); }
}

bindControls();
renderGroupList();
renderLiveInfo();
if (location.protocol.startsWith("http")) { pollLiveStatus(); setInterval(pollLiveStatus, 3000); }
uiSetRoot(menuPage);
(function tick() {
  loop();
  requestAnimationFrame(tick);
})();
