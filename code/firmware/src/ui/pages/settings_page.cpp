#include "ui/pages/settings_page.h"
#include "ui/pages/wifi_page.h"
#include "ui/widgets/list.h"

// Set a page (2nd field) to make a row open it and show ">".
static const ListItem ITEMS[] = {
  {"Wi-Fi", &wifiPage, nullptr, &ICON_SM_WIFI},
  {"About", nullptr, nullptr, &ICON_SM_INFO},
};
static List list = {ITEMS, ITEM_COUNT(ITEMS)};

static void draw() { listDraw(list); }
static void onButton(Button b) { listHandle(list, b); }
static void onEnter() { listReset(list); }

const Page settingsPage = {"Settings", draw, onButton, onEnter};
