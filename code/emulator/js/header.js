// The bar along the top (ui/header).
const TEXT_Y = idiv(HEADER_H - FONT_H, 2), BACK_GAP = 4;

function drawHeaderTitle(name) {
  printCentred(name, idiv(HEADER_H - FONT_INK_H + 1, 2));
}

function drawHeader(name, canGoBack) {
  const d = display;
  const bat = uiStatus.charging ? ICON_BATTERY_CHARGING : ICON_BATTERY;
  const batX = SCREEN_W - 2 - bat.w;
  const wifiX = batX - 5 - ICON_WIFI.w;
  drawIcon(d, bat, batX, 4, uiStatus.batteryPct);
  drawIcon(d, ICON_WIFI, wifiX, 4, uiStatus.wifiBars);

  let left = 0;
  if (canGoBack) { drawIcon(d, ICON_BACK, 0, TEXT_Y); left = ICON_BACK.w + BACK_GAP; }

  const maxChars = idiv(wifiX - 1 - left, FONT_W);
  printText(name.length <= maxChars ? name : name.substring(0, maxChars - 1) + ".", left, TEXT_Y);
}
