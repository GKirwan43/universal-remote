// ---- loader
const L_TILES = 5, L_TILE_W = 12, L_TILE_H = 14, L_PITCH = 16, L_LABEL_Y = SCREEN_H - FONT_H - 3;
const L_CYCLE = 1024, L_STAGGER = 51, L_PERIOD_MS = 3632;
const COS_Q = [256, 255, 251, 245, 237, 226, 213, 198, 181, 162, 142, 121, 98, 74, 50, 25, 0];
function cosPhase(ph) {
  const a = idiv(ph, 8);
  if (a <= 16) return COS_Q[a];
  if (a <= 32) return -COS_Q[32 - a];
  if (a <= 48) return -COS_Q[a - 32];
  return COS_Q[64 - a];
}
function loaderDraw(label) {
  const d = display;
  const t = millis() % L_PERIOD_MS;
  const base = idiv(t * 282, 1000);
  const cy = label ? BODY_Y + 20 : BODY_Y + idiv(BODY_H, 2);
  for (let i = 0; i < L_TILES; i++) {
    let q = (base - i * L_STAGGER) % L_CYCLE;
    if (q < 0) q += L_CYCLE;
    const ph = q < 256 ? q : q < 512 ? 256 : q < 768 ? q - 256 : 512;
    const c = cosPhase(ph);
    const w = Math.max(1, idiv(Math.abs(c) * L_TILE_W, 256));
    const x = idiv(SCREEN_W, 2) + (i - idiv(L_TILES, 2)) * L_PITCH - idiv(w, 2);
    const y = cy - idiv(L_TILE_H, 2);
    if (c > 0) d.fillRect(x, y, w, L_TILE_H, 1);
    else d.drawRect(x, y, Math.max(w, 2), L_TILE_H, 1);
  }
  if (label) printCentred(label, L_LABEL_Y);
}
