// Starting up and the main loop (main.cpp).
const FRAME_MS = 33;
let lastFrame = 0, dirty = true;
const presses = [];

function boot() {
  restartAt = 0;
  bootedAt = millis();
  uiSetRoot(menuPage);
  const updated = updaterBootMessage();
  if (updated) modalShow(updated);
  dirty = true;
}

function loop() {
  updaterState();                     // simulated on the clock: an install that just ended asks for a restart
  if (restartDue()) boot();
  if (uiPage() === setupPage && storeSetupDone()) { uiSetRoot(menuPage); dirty = true; }
  if (uiPage() !== setupPage && !storeSetupDone()) { uiSetRoot(setupPage); dirty = true; }   // emulator only: un-finish setup

  if (presses.length) { uiHandle(presses.shift()); dirty = true; }
  if (uiAnimating() && millis() - lastFrame >= FRAME_MS) dirty = true;
  if (animWakeDue()) dirty = true;    // a page asked to be redrawn later (a clock, a network poll)

  if (dirty) { dirty = false; uiRender(); lastFrame = millis(); }
}

bindControls();
renderGroupList();
renderLiveInfo();
if (location.protocol.startsWith("http")) { pollLiveStatus(); setInterval(pollLiveStatus, 3000); }
boot();
(function tick() {
  loop();
  requestAnimationFrame(tick);
})();
