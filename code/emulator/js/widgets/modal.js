// ---- modal (ui/widgets/modal): a message box with an OK button on top of the current page.
const MODAL_COLS = 20, MODAL_ROWS = 3, MODAL_LINE_H = FONT_H + 1, MODAL_PAD = 4, MODAL_BTN_H = 11;
const MODAL_BTN_Y = SCREEN_H - MODAL_PAD - MODAL_BTN_H, MODAL_TEXT_Y = BODY_Y + MODAL_PAD;
const MODAL_TEXT_H = MODAL_ROWS * MODAL_LINE_H - 1;
const modal = { open: false, closesPage: false, text: "", lines: [], top: 0 };

function modalWrap(text) {
  const lines = [];
  let i = 0;
  while (i < text.length) {
    let end = Math.min(text.length, i + MODAL_COLS);
    if (end < text.length) {
      const sp = text.lastIndexOf(" ", end);
      if (sp > i) end = sp;
    }
    lines.push(text.substring(i, end));
    i = end;
    while (i < text.length && text[i] === " ") i++;
  }
  return lines;
}
// closesPage: the page has nothing to show, so closing the box closes the page too.
function modalShow(text, closesPage = false) {
  modal.closesPage = closesPage;
  if (modal.open && text === modal.text) return;      // same message again: keep the scroll position
  modal.text = text; modal.lines = modalWrap(text); modal.top = 0; modal.open = true;
}
const modalClear = () => { modal.open = false; };
const modalOpen = () => modal.open;

function modalHandle(b) {
  const m = modal;
  if (b === BTN.UP) m.top = Math.max(0, m.top - 1);
  else if (b === BTN.DOWN) m.top = Math.min(Math.max(0, m.lines.length - MODAL_ROWS), m.top + 1);
  else if (b === BTN.CENTRE || b === BTN.BACK) { m.open = false; return m.closesPage; }
  return false;
}

// Just the box, for a page that handles its own buttons: up to three lines of text above one button.
function modalBox(lines, button) {
  const d = display;
  d.fillRect(0, BODY_Y, SCREEN_W, BODY_H, 0);
  d.drawRoundRect(0, BODY_Y, SCREEN_W, BODY_H, 3, 1);

  const y = MODAL_TEXT_Y + idiv((MODAL_ROWS - lines.length) * MODAL_LINE_H, 2);   // fewer lines: centred
  lines.forEach((s, i) => printCentred(s, y + i * MODAL_LINE_H));
  d.fillRoundRect(MODAL_PAD, MODAL_BTN_Y, SCREEN_W - 2 * MODAL_PAD, MODAL_BTN_H, 2, 1);
  printCentred(button, MODAL_BTN_Y + 2, 0);
}

function modalDraw() {
  const m = modal, count = m.lines.length;
  if (!m.open) return;
  modalBox(m.lines.slice(m.top, m.top + MODAL_ROWS), "OK");
  if (count > MODAL_ROWS) {                                                // scroll thumb
    const thumbH = Math.max(4, idiv(MODAL_TEXT_H * MODAL_ROWS, count));
    display.drawFastVLine(SCREEN_W - 3, MODAL_TEXT_Y + idiv((MODAL_TEXT_H - thumbH) * m.top, count - MODAL_ROWS), thumbH, 1);
  }
}
