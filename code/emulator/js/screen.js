// Paints the display on the canvas.
const screenEl = document.getElementById("screen"), ctx = screenEl.getContext("2d");
const SCALE = 6;
const COLOR_OFF = "#050709", COLOR_HEADER = "#ffd23c", COLOR_BODY = "#43b8ff";

function paintScreen() {
  ctx.fillStyle = COLOR_OFF;
  ctx.fillRect(0, 0, screenEl.width, screenEl.height);
  for (let y = 0; y < SCREEN_H; y++) {
    ctx.fillStyle = y < HEADER_H ? COLOR_HEADER : COLOR_BODY;
    for (let x = 0; x < SCREEN_W; x++)
      if (display.buf[y * SCREEN_W + x]) ctx.fillRect(x * SCALE, y * SCALE, SCALE - 1, SCALE - 1);
  }
}
