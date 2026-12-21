// Port of the Adafruit GFX drawing functions the firmware uses.
class Gfx {
  // One byte per pixel. `invert` = SSD1306 behaviour for colour 2; a GFXcanvas1 just sets the pixel.
  constructor(w, h, invert = false) {
    this.w = w; this.h = h; this.invert = invert;
    this.buf = new Uint8Array(w * h);
    this.textColor = 1; this.size = 1; this.cx = 0; this.cy = 0;
  }
  fillScreen(c) { this.buf.fill(c ? 1 : 0); }
  clearDisplay() { this.buf.fill(0); }
  setTextSize(n) { this.size = n; }
  setTextColor(c) { this.textColor = c; }
  setCursor(x, y) { this.cx = x; this.cy = y; }

  drawPixel(x, y, c) {
    if (x < 0 || y < 0 || x >= this.w || y >= this.h) return;
    const i = y * this.w + x;
    if (c === 2 && this.invert) this.buf[i] ^= 1;
    else this.buf[i] = c ? 1 : 0;
  }
  getPixel(x, y) {
    return (x < 0 || y < 0 || x >= this.w || y >= this.h) ? 0 : this.buf[y * this.w + x];
  }
  drawFastHLine(x, y, w, c) { for (let i = 0; i < w; i++) this.drawPixel(x + i, y, c); }
  drawFastVLine(x, y, h, c) { for (let j = 0; j < h; j++) this.drawPixel(x, y + j, c); }
  fillRect(x, y, w, h, c) { for (let i = x; i < x + w; i++) this.drawFastVLine(i, y, h, c); }
  drawRect(x, y, w, h, c) {
    this.drawFastHLine(x, y, w, c); this.drawFastHLine(x, y + h - 1, w, c);
    this.drawFastVLine(x, y, h, c); this.drawFastVLine(x + w - 1, y, h, c);
  }
  drawLine(x0, y0, x1, y1, c) {
    const steep = Math.abs(y1 - y0) > Math.abs(x1 - x0);
    if (steep) { [x0, y0] = [y0, x0]; [x1, y1] = [y1, x1]; }
    if (x0 > x1) { [x0, x1] = [x1, x0]; [y0, y1] = [y1, y0]; }
    const dx = x1 - x0, dy = Math.abs(y1 - y0);
    let err = idiv(dx, 2);
    const ystep = y0 < y1 ? 1 : -1;
    for (; x0 <= x1; x0++) {
      if (steep) this.drawPixel(y0, x0, c); else this.drawPixel(x0, y0, c);
      err -= dy;
      if (err < 0) { y0 += ystep; err += dx; }
    }
  }
  drawCircleHelper(x0, y0, r, corner, c) {
    let f = 1 - r, ddF_x = 1, ddF_y = -2 * r, x = 0, y = r;
    while (x < y) {
      if (f >= 0) { y--; ddF_y += 2; f += ddF_y; }
      x++; ddF_x += 2; f += ddF_x;
      if (corner & 4) { this.drawPixel(x0 + x, y0 + y, c); this.drawPixel(x0 + y, y0 + x, c); }
      if (corner & 2) { this.drawPixel(x0 + x, y0 - y, c); this.drawPixel(x0 + y, y0 - x, c); }
      if (corner & 8) { this.drawPixel(x0 - y, y0 + x, c); this.drawPixel(x0 - x, y0 + y, c); }
      if (corner & 1) { this.drawPixel(x0 - y, y0 - x, c); this.drawPixel(x0 - x, y0 - y, c); }
    }
  }
  fillCircleHelper(x0, y0, r, corners, delta, c) {
    let f = 1 - r, ddF_x = 1, ddF_y = -2 * r, x = 0, y = r, px = x, py = y;
    delta++;
    while (x < y) {
      if (f >= 0) { y--; ddF_y += 2; f += ddF_y; }
      x++; ddF_x += 2; f += ddF_x;
      if (x < y + 1) {
        if (corners & 1) this.drawFastVLine(x0 + x, y0 - y, 2 * y + delta, c);
        if (corners & 2) this.drawFastVLine(x0 - x, y0 - y, 2 * y + delta, c);
      }
      if (y !== py) {
        if (corners & 1) this.drawFastVLine(x0 + py, y0 - px, 2 * px + delta, c);
        if (corners & 2) this.drawFastVLine(x0 - py, y0 - px, 2 * px + delta, c);
        py = y;
      }
      px = x;
    }
  }
  drawCircle(x0, y0, r, c) {
    this.drawPixel(x0, y0 + r, c); this.drawPixel(x0, y0 - r, c);
    this.drawPixel(x0 + r, y0, c); this.drawPixel(x0 - r, y0, c);
    this.drawCircleHelper(x0, y0, r, 15, c);
  }
  fillCircle(x0, y0, r, c) {
    this.drawFastVLine(x0, y0 - r, 2 * r + 1, c);
    this.fillCircleHelper(x0, y0, r, 3, 0, c);
  }
  drawRoundRect(x, y, w, h, r, c) {
    r = Math.min(r, idiv(Math.min(w, h), 2));
    this.drawFastHLine(x + r, y, w - 2 * r, c); this.drawFastHLine(x + r, y + h - 1, w - 2 * r, c);
    this.drawFastVLine(x, y + r, h - 2 * r, c); this.drawFastVLine(x + w - 1, y + r, h - 2 * r, c);
    this.drawCircleHelper(x + r, y + r, r, 1, c);
    this.drawCircleHelper(x + w - r - 1, y + r, r, 2, c);
    this.drawCircleHelper(x + w - r - 1, y + h - r - 1, r, 4, c);
    this.drawCircleHelper(x + r, y + h - r - 1, r, 8, c);
  }
  fillRoundRect(x, y, w, h, r, c) {
    r = Math.min(r, idiv(Math.min(w, h), 2));
    this.fillRect(x + r, y, w - 2 * r, h, c);
    this.fillCircleHelper(x + w - r - 1, y + r, r, 1, h - 2 * r - 1, c);
    this.fillCircleHelper(x + r, y + r, r, 2, h - 2 * r - 1, c);
  }
  fillTriangle(x0, y0, x1, y1, x2, y2, c) {
    let a, b, y, last;
    if (y0 > y1) { [y0, y1] = [y1, y0]; [x0, x1] = [x1, x0]; }
    if (y1 > y2) { [y2, y1] = [y1, y2]; [x2, x1] = [x1, x2]; }
    if (y0 > y1) { [y0, y1] = [y1, y0]; [x0, x1] = [x1, x0]; }
    if (y0 === y2) {
      a = b = x0;
      if (x1 < a) a = x1; else if (x1 > b) b = x1;
      if (x2 < a) a = x2; else if (x2 > b) b = x2;
      this.drawFastHLine(a, y0, b - a + 1, c);
      return;
    }
    const dx01 = x1 - x0, dy01 = y1 - y0, dx02 = x2 - x0, dy02 = y2 - y0, dx12 = x2 - x1, dy12 = y2 - y1;
    let sa = 0, sb = 0;
    last = (y1 === y2) ? y1 : y1 - 1;
    for (y = y0; y <= last; y++) {
      a = x0 + idiv(sa, dy01); b = x0 + idiv(sb, dy02);
      sa += dx01; sb += dx02;
      if (a > b) [a, b] = [b, a];
      this.drawFastHLine(a, y, b - a + 1, c);
    }
    sa = dx12 * (y - y1); sb = dx02 * (y - y0);
    for (; y <= y2; y++) {
      a = x1 + idiv(sa, dy12); b = x0 + idiv(sb, dy02);
      sa += dx12; sb += dx02;
      if (a > b) [a, b] = [b, a];
      this.drawFastHLine(a, y, b - a + 1, c);
    }
  }
  // 1-bit bitmap, MSB first rows (the icons' bitmap format).
  drawBitmap(x, y, bits, w, h, c) {
    const bw = (w + 7) >> 3;
    for (let j = 0; j < h; j++)
      for (let i = 0; i < w; i++)
        if (bits[j * bw + (i >> 3)] & (128 >> (i & 7))) this.drawPixel(x + i, y + j, c);
  }
  // Copy the lit pixels of another Gfx (what drawBitmap(canvas.getBuffer()) does on the device).
  blitLit(src, x, y, c = 1) {
    for (let j = 0; j < src.h; j++)
      for (let i = 0; i < src.w; i++)
        if (src.buf[j * src.w + i]) this.drawPixel(x + i, y + j, c);
  }
  drawChar(x, y, ch, c) {
    for (let i = 0; i < 5; i++) {
      let line = FONT[ch * 5 + i];
      for (let j = 0; j < 8; j++, line >>= 1)
        if (line & 1) this.fillRect(x + i * this.size, y + j * this.size, this.size, this.size, c);
    }
  }
  print(s) {
    s = String(s);
    for (let k = 0; k < s.length; k++) {
      const ch = s.charCodeAt(k) & 0xff;
      if (ch === 10) { this.cx = 0; this.cy += 8 * this.size; }
      else if (ch !== 13) { this.drawChar(this.cx, this.cy, ch, this.textColor); this.cx += 6 * this.size; }
    }
  }
}
