// ---- info rows
const INFO_ROW_H = 10, INFO_TEXT_X = 6, INFO_TEXT_DY = idiv(INFO_ROW_H - FONT_H, 2);
const INFO_MAX_CHARS = idiv(SCREEN_W - INFO_TEXT_X, FONT_W);
const INFO_BTN_H = FONT_H + 6, INFO_BTN_Y = BODY_Y + BODY_H - INFO_BTN_H - 2;

function infoDraw(rows, button) {
  rows.forEach((r, i) => {
    let t = `${r.label}: ${r.value()}`;
    if (t.length > INFO_MAX_CHARS) t = t.substring(0, INFO_MAX_CHARS - 1) + ".";
    printText(t, INFO_TEXT_X, BODY_Y + i * INFO_ROW_H + INFO_TEXT_DY);
  });
  if (!button) return;
  display.fillRoundRect(3, INFO_BTN_Y, SCREEN_W - 6, INFO_BTN_H, 3, 1);
  printCentred(button, INFO_BTN_Y + idiv(INFO_BTN_H - FONT_H, 2) + 1, 0);
}
