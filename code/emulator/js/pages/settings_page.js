// Settings
const settingsItems = [
  { label: "Wi-Fi", target: wifiPage, icon: ICON_SM_WIFI },
  { label: "About", icon: ICON_SM_INFO },
];
const settingsList = makeList(settingsItems, settingsItems.length);
const settingsPage = {
  name: "Settings",
  draw() { listDraw(settingsList); },
  onButton(b) { listHandle(settingsList, b); },
  onEnter() { listReset(settingsList); },
};
