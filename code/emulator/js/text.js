// Plain text on the screen, on one line (ui/text).
function printText(s, x, y, color = 1, size = 1) {
  const d = display;
  d.setTextSize(size);
  d.setTextColor(color);
  d.setCursor(x, y);
  d.print(s);
}
// Across the screen.
function printCentred(s, y, color = 1, size = 1) {
  printText(s, idiv(SCREEN_W - textWidth(s) * size, 2), y, color, size);
}
