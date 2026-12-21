// Settings
const settingsItems = [
  { label: "Wi-Fi", target: wifiPage, icon: ICON_SM_WIFI },
  { label: "Updates", target: updatesPage, icon: ICON_SM_UPDATE },
  { label: "About", target: aboutPage, icon: ICON_SM_INFO },
  { label: "Restart", onSelect: () => uiPush(restartPage), icon: ICON_SM_POWER },
];
const settingsList = makeList(settingsItems, settingsItems.length);
const settingsPage = {
  name: "Settings",
  draw() { listDraw(settingsList); },
  onButton(b) { listHandle(settingsList, b); },
  onEnter() { listReset(settingsList); },
};
