// Page stack and rendering (ui/ui).
const display = new Gfx(SCREEN_W, SCREEN_H, true);
const MAX_DEPTH = 8;
const stack = [];
const uiPage = () => stack.length ? stack[stack.length - 1] : null;
const enter = p => { if (p.onEnter) p.onEnter(); };
function uiSetRoot(p) { modalClear(); stack.length = 0; stack.push(p); enter(p); }
function uiPush(p) { if (stack.length >= MAX_DEPTH) return; stack.push(p); enter(p); }
function uiPop() { if (stack.length > 1) stack.pop(); }

const BOOT_MS = 1500;
let bootedAt = 0;                                 // set by main.js
const uiLoading = () => millis() - bootedAt < BOOT_MS || restartPending();   // the one loading screen for starting up and restarting
const uiAnimating = () => animFrameActive() || uiLoading();

function uiRender() {
  animFrameBegin();
  display.clearDisplay();
  if (uiLoading()) {                              // whatever page is open
    loaderDraw(true);
    animRequestFrame();                           // one more after the last, to show the page
    paintScreen();
    return;
  }
  const p = uiPage();
  if (p) {
    const solo = p.soloTitle ? p.soloTitle() : null;      // instead of the header for now
    if (solo || p.header === "TitleOnly") drawHeaderTitle(solo || p.name);
    else drawHeader(p.name, stack.length > 1 ? ICON_BACK : null, p.header !== "NoStatus");
    p.draw();
  }
  modalDraw();
  paintScreen();
}

function uiHandle(b) {
  if (uiLoading()) return;
  if (modalOpen()) { if (modalHandle(b)) uiPop(); return; }
  const p = uiPage();
  if (b === BTN.BACK && stack.length > 1) {
    if (!p.onBack || !p.onBack()) uiPop();           // onBack: true = the page dealt with it
    return;
  }
  if (p && p.onButton) p.onButton(b);
}
