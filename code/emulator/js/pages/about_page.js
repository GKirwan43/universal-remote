// Settings > About
function aboutUptime() {
  const s = idiv(millis() - bootedAt, 1000);
  if (s < 3600) return `${idiv(s, 60)}m ${s % 60}s`;
  if (s < 86400) return `${idiv(s, 3600)}h ${idiv(s, 60) % 60}m`;
  return `${idiv(s, 86400)}d ${idiv(s, 3600) % 24}h`;
}
const aboutRows = [
  { label: "Version", value: fwVersion },
  { label: "Board", value: () => BOARD_NAME },
  { label: "Uptime", value: aboutUptime },
  { label: "Free memory", value: () => "180 KB" },
];
const aboutPage = {
  name: "About",
  draw() { infoDraw(aboutRows); animRequestFrameIn(1000); },
};
