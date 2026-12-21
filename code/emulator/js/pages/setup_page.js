// Setup (shown until the first Wi-Fi is set up)
const setupPage = {
  name: "Setup", header: "TitleOnly",
  draw() {
    const lines = ["Connect to", `"${wifiApSsid()}"`, "to set up."], LINE_H = FONT_H + 4;
    const y = BODY_Y + idiv(BODY_H - ((lines.length - 1) * LINE_H + FONT_INK_H) + 1, 2);
    lines.forEach((line, i) => printCentred(line, y + i * LINE_H));
  },
};
