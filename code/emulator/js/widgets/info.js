// ---- info rows
const INFO_ROW_H = 10, INFO_TEXT_X = 6, INFO_TEXT_DY = idiv(INFO_ROW_H - FONT_H, 2);
const INFO_MAX_CHARS = idiv(SCREEN_W - INFO_TEXT_X, FONT_W);
const INFO_BTN_H = FONT_H + 6, INFO_BTN_Y = BODY_Y + BODY_H - INFO_BTN_H - 2;
const INFO_ROW_H_ALONE = 12;                      // rows without a button: there is room to spare

function infoDraw(rows, button) {
  const rowH = button ? INFO_ROW_H : INFO_ROW_H_ALONE;
  const blockH = (rows.length - 1) * rowH + FONT_INK_H;
  const top = button ? BODY_Y + INFO_TEXT_DY : Math.max(BODY_CY - idiv(blockH, 2), BODY_Y + 1);
  rows.forEach((r, i) => {
    // The colon is a dot in the middle of its cell: pulled 1 px in, and no space after it, or the gap looks huge.
    const y = top + i * rowH, colonX = INFO_TEXT_X + r.label.length * FONT_W - 1;
    const maxChars = INFO_MAX_CHARS - r.label.length - 1;
    let v = r.value();
    if (v.length > maxChars) v = v.substring(0, maxChars - 1) + ".";
    printText(r.label, INFO_TEXT_X, y);
    printText(":", colonX, y);
    printText(v, colonX + FONT_W + 1, y);
  });
  if (!button) return;
  display.fillRoundRect(3, INFO_BTN_Y, SCREEN_W - 6, INFO_BTN_H, 3, 1);
  printCentred(button, INFO_BTN_Y + idiv(INFO_BTN_H - FONT_H, 2) + 1, 0);
}
