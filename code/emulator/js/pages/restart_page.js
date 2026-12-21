// Settings > Restart
const restartPage = {
  name: "Restart",
  draw() { modalBox(["Restart the remote?"], "Restart"); },
  onButton(b) { if (b === BTN.CENTRE) restartDevice(); },
};
