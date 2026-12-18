#include "ui/pages/wifi_page.h"
#include "ui/widgets/info.h"
#include "ui/widgets/widget.h"
#include "net/wifi_mgr.h"

static String ip() { return wifiConnected() ? wifiIp().toString() : String("-"); }
static String mac()
{
  String m = wifiMac();
  m.replace(":", "");          // 12 chars so "MAC: " + value fits on one line
  return m;
}

static const InfoRow ROWS[] = {
  {"SSID", wifiSsid},
  {"IP", ip},
  {"MAC", mac},
};

static void draw() { infoDraw(ROWS, ITEM_COUNT(ROWS), wifiConnected() ? "Disconnect" : "Connect"); }

static void onButton(Button b)
{
  if (b != BTN_CENTRE)
    return;
  if (wifiConnected())
    wifiDisconnect();
  else
    wifiReconnect();
}

const Page wifiPage = {"Wi-Fi", draw, onButton, nullptr};
