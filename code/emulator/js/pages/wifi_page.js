// Settings > Wi-Fi
const wifiRows = [
  { label: "SSID", value: wifiSsid },
  { label: "IP", value: () => wifiConnected() ? wifiIp() : "-" },
  { label: "MAC", value: () => wifiMac().replaceAll(":", "") },
];
const wifiPage = {
  name: "Wi-Fi",
  draw() { infoDraw(wifiRows, wifiConnected() ? "Disconnect" : "Connect"); },
  onButton(b) {
    if (b !== BTN.CENTRE) return;
    if (wifiConnected()) wifiDisconnect(); else wifiReconnect();
  },
};
