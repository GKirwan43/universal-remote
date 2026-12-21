#include "ui/pages/settings_page.h"
#include "ui/pages/wifi_page.h"
#include "ui/pages/updates_page.h"
#include "ui/pages/about_page.h"
#include "ui/pages/restart_page.h"
#include "ui/widgets/list.h"
#include "ui/ui.h"

static void restart() { uiPush(&restartPage); }   // an action, so no ">": the page only asks if you're sure

// Set a page (2nd field) to make a row open it and show ">".
static const ListItem ITEMS[] = {
  {"Wi-Fi", &wifiPage, nullptr, &ICON_SM_WIFI},
  {"Updates", &updatesPage, nullptr, &ICON_SM_UPDATE},
  {"About", &aboutPage, nullptr, &ICON_SM_INFO},
  {"Restart", nullptr, restart, &ICON_SM_POWER},
};
static List list = {ITEMS, ITEM_COUNT(ITEMS)};

static void draw() { listDraw(list); }
static void onButton(Button b) { listHandle(list, b); }
static void onEnter() { listReset(list); }

const Page settingsPage = {"Settings", draw, onButton, onEnter};
