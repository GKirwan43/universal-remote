#include "net/wifi_mgr.h"
#include "store/settings_store.h"
#include "ui/status.h"
#include <WiFi.h>

static constexpr uint32_t TRY_TIMEOUT_MS = 20000;     // give up on new credentials after this
static constexpr uint32_t FALLBACK_AP_MS = 30000;     // saved network unreachable this long: open the setup AP
static constexpr uint32_t AP_IDLE_CLOSE_MS = 30000;   // home network up + no phone on the AP this long: close it
                                                      // (long enough for a phone to rejoin after a channel switch)

static constexpr const char *AP_SSID = "Universal Remote";
static bool apOn = false;
static uint32_t lostSince = 0;        // when the home network was last seen down (0 = connected)
static uint32_t apIdleSince = 0;      // when the last phone left the AP (0 = a phone is on it)
static bool setUpThisBoot = false;    // setup finished since power-on: the website shows the result

static WifiTry tryState = WifiTry::Idle;
static String trySsid, tryPass;
static uint32_t tryStart = 0;
static const char *tryError = "";

// ---- Access point ----

static void apStart()
{
  if (apOn)
    return;
  WiFi.mode(WIFI_AP_STA);   // STA stays on so we can scan and connect
  WiFi.softAP(AP_SSID);      // open network: the web account protects the settings
  apOn = true;
  Serial.printf("Setup AP \"%s\" up at %s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
}

static void apStop()
{
  if (!apOn)
    return;
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  apOn = false;
  Serial.println("Setup AP closed");
}

static void beginSaved()
{
  String ssid, pass;
  if (storeGetWifi(ssid, pass))
    WiFi.begin(ssid.c_str(), pass.isEmpty() ? nullptr : pass.c_str());
  else
    WiFi.disconnect();
}

void wifiBegin()
{
  WiFi.persistent(false);   // credentials live in our own store, not the SDK's
  WiFi.setHostname("remote");
  WiFi.setAutoReconnect(true);

  // Until setup is finished the setup AP stays up, even if a home network is already saved.
  if (storeSetupDone())
    WiFi.mode(WIFI_STA);
  else
    apStart();
  beginSaved();
  lostSince = millis();
}

// ---- Getters ----

bool wifiApActive() { return apOn; }
const char *wifiApSsid() { return AP_SSID; }
IPAddress wifiApIp() { return WiFi.softAPIP(); }

bool wifiConnected() { return WiFi.status() == WL_CONNECTED; }
IPAddress wifiIp() { return WiFi.localIP(); }
String wifiMac() { return WiFi.macAddress(); }

void wifiDisconnect()
{
  WiFi.setAutoReconnect(false);
  WiFi.disconnect();
}

void wifiReconnect()
{
  WiFi.setAutoReconnect(true);
  beginSaved();
}

String wifiSsid()
{
  if (wifiConnected())
    return WiFi.SSID();
  String ssid, pass;
  storeGetWifi(ssid, pass);
  return ssid;
}

bool wifiJustSetUp() { return setUpThisBoot && apOn; }
WifiTry wifiTryState() { return tryState; }
const char *wifiTryError() { return tryError; }

// ---- Trying new credentials ----

void wifiTry(const String &ssid, const String &pass)
{
  trySsid = ssid;
  tryPass = pass;
  tryError = "";
  WiFi.scanDelete();
  WiFi.disconnect();
  WiFi.begin(ssid.c_str(), pass.isEmpty() ? nullptr : pass.c_str());
  tryStart = millis();
  tryState = WifiTry::Trying;
  Serial.printf("Trying Wi-Fi \"%s\"\n", ssid.c_str());
}

static void updateTry()
{
  wl_status_t st = WiFi.status();
  if (st == WL_CONNECTED && WiFi.SSID() == trySsid)
  {
    storeSetWifi(trySsid, tryPass);
    tryPass = "";
    tryState = WifiTry::Ok;
    if (!storeSetupDone())
    {
      storeSetSetupDone();       // first Wi-Fi connected = setup finished; main shows the menu
      setUpThisBoot = true;
      Serial.println("Setup finished");
    }
    Serial.printf("Connected to \"%s\", IP %s (saved)\n", trySsid.c_str(), WiFi.localIP().toString().c_str());
    return;
  }
  if (millis() - tryStart < TRY_TIMEOUT_MS && st != WL_CONNECT_FAILED)
    return;

  tryError = st == WL_NO_SSID_AVAIL ? "Network not found." : "Couldn't connect. Check the password.";
  tryPass = "";
  tryState = WifiTry::Failed;
  Serial.printf("Wi-Fi \"%s\" failed (status %d)\n", trySsid.c_str(), st);
  beginSaved();   // go back to the network that worked before, if any
}

// ---- Scanning ----

void wifiScanStart()
{
  if (tryState == WifiTry::Trying || WiFi.scanComplete() == WIFI_SCAN_RUNNING)
    return;
  WiFi.scanDelete();
  WiFi.scanNetworks(true);   // async: poll wifiScanResult()
}

int wifiScanResult() { return WiFi.scanComplete(); }
void wifiScanClear() { WiFi.scanDelete(); }

// ---- Loop ----

static int apClients() { return apOn ? WiFi.softAPgetStationNum() : 0; }   // phones on the setup AP

static int barsFor(int rssi)
{
  if (rssi >= -55) return 4;
  if (rssi >= -65) return 3;
  if (rssi >= -75) return 2;
  return 1;
}

bool wifiUpdate()
{
  const uint32_t now = millis();
  static uint32_t lastRun = 0;
  if (now - lastRun < 200)   // nothing here needs to be faster
    return false;
  lastRun = now;

  if (tryState == WifiTry::Trying)
    updateTry();

  const bool up = wifiConnected();

  if (tryState != WifiTry::Trying)
  {
    if (up)
    {
      lostSince = 0;
      // Setup done and the home network is up: close the setup AP once nobody is using it.
      // The user leaves it themselves; joining the phone back to home Wi-Fi is enough.
      if (apOn && storeSetupDone())
      {
        if (apClients() > 0)
          apIdleSince = 0;
        else if (!apIdleSince)
          apIdleSince = now;
        else if (now - apIdleSince > AP_IDLE_CLOSE_MS)
          apStop();
      }
    }
    else
    {
      apIdleSince = 0;
      if (!lostSince)
        lostSince = now;
      if (!apOn && now - lostSince > FALLBACK_AP_MS)
      {
        Serial.println("Saved Wi-Fi unreachable: opening the setup AP");
        apStart();
      }
    }
  }

  // Report changes worth a redraw.
  static int lastBars = -1, lastClients = -1;
  static bool lastAp = false;
  static WifiTry lastTry = WifiTry::Idle;
  static uint32_t lastIp = 0;

  uiStatus.wifiBars = up ? barsFor(WiFi.RSSI()) : 0;
  const int clients = apClients();
  const uint32_t ip = up ? (uint32_t)WiFi.localIP() : 0;

  bool changed = uiStatus.wifiBars != lastBars || clients != lastClients || apOn != lastAp ||
                 tryState != lastTry || ip != lastIp;
  lastBars = uiStatus.wifiBars;
  lastClients = clients;
  lastAp = apOn;
  lastTry = tryState;
  lastIp = ip;
  return changed;
}
