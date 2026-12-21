// The bar along the top (ui/header).
const TEXT_Y = idiv(HEADER_H - FONT_H, 2);
const HEADER_TEXT_X = 9;                             // where the name starts after an icon

function drawHeaderTitle(name) {
  printCentred(name, idiv(HEADER_H - FONT_INK_H + 1, 2));
}

const drawBackIcon = icon => drawIcon(display, icon, 0, TEXT_Y);

// backIcon: what Back does ("<", or pause in a game; null = nothing). status: Wi-Fi and battery too.
function drawHeader(name, backIcon, status = true) {
  const d = display;
  let right = SCREEN_W;                              // where the title has to end
  if (status) {
    const bat = uiStatus.charging ? ICON_BATTERY_CHARGING : ICON_BATTERY, batX = SCREEN_W - 2 - bat.w;
    right = batX - 5 - ICON_WIFI.w;
    drawIcon(d, bat, batX, 4, uiStatus.batteryPct);
    drawIcon(d, ICON_WIFI, right, 4, uiStatus.wifiBars);
  }

  let left = 0;
  if (backIcon) { drawBackIcon(backIcon); left = HEADER_TEXT_X; }

  const maxChars = idiv(right - 1 - left, FONT_W);
  printText(name.length <= maxChars ? name : name.substring(0, maxChars - 1) + ".", left, TEXT_Y);
}
