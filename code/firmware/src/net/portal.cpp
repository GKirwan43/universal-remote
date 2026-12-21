#include "net/portal.h"
#include "net/portal_html.h"
#include "net/auth.h"
#include "net/wifi_mgr.h"
#include "net/ha_client.h"
#include "net/updater.h"
#include "net/spotify/spotify_auth.h"
#include "config/version.h"
#include "drivers/restart.h"
#include "store/settings_store.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <algorithm>
#include <vector>

static WebServer server(80);
static DNSServer dns;
static bool dnsOn = false;

// ---- Helpers ----

static String jsonStr(const String &s)
{
  String o = "\"";
  for (char c : s)
  {
    if (c == '"' || c == '\\')
    {
      o += '\\';
      o += c;
    }
    else if ((uint8_t)c < 0x20)
    {
      char buf[7];
      snprintf(buf, sizeof buf, "\\u%04x", c);
      o += buf;
    }
    else
      o += c;
  }
  return o + "\"";
}

static const char *jsonBool(bool b) { return b ? "true" : "false"; }

static void sendJson(int code, const String &body)
{
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", body);
}

static void sendError(int code, const char *msg) { sendJson(code, "{\"error\":" + jsonStr(msg) + "}"); }

static String sessionToken()
{
  String c = server.header("Cookie");
  int i = c.indexOf("sid=");
  return i < 0 ? String() : c.substring(i + 4, i + 4 + 32);
}

static void setSessionCookie(const String &token)
{
  server.sendHeader("Set-Cookie", "sid=" + token + "; Path=/; HttpOnly; SameSite=Strict");
}

static bool loggedIn() { return authSessionValid(sessionToken()); }

// Sends 401 and returns false if the request isn't from a logged-in session.
static bool requireLogin()
{
  if (loggedIn())
    return true;
  sendError(401, "Please log in.");
  return false;
}

// ---- Handlers ----

static void handleRoot()
{
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html; charset=utf-8", PORTAL_HTML);
}

static String wifiJson()
{
  String j = "{\"saved\":" + jsonStr(wifiSsid());
  if (wifiConnected())
    j += ",\"ip\":" + jsonStr(wifiIp().toString());
  return j + "}";
}

static String updateJson()
{
  static const char *const NAMES[] = {"idle", "checking", "upToDate", "available", "installing", "installed", "failed"};
  return "{\"installed\":" + jsonStr(FW_VERSION) + ",\"latest\":" + jsonStr(updaterLatest()) +
         ",\"state\":\"" + NAMES[(int)updaterState()] + "\",\"progress\":" + String(updaterProgress()) +
         ",\"error\":" + jsonStr(updaterError()) + "}";
}

static void handleState()
{
  const bool in = loggedIn();
  String j = String("{\"hasAccount\":") + jsonBool(authHasAccount()) +
             ",\"loggedIn\":" + jsonBool(in) +
             ",\"setupDone\":" + jsonBool(storeSetupDone());
  if (in)
  {
    String haUrl, haToken, spClient, spRefresh, spUser;
    const bool haSet = storeGetHa(haUrl, haToken);
    const bool spSet = storeGetSpotify(spClient, spRefresh, spUser);
    j += ",\"wifi\":" + wifiJson() +
         ",\"tryError\":" + jsonStr(wifiTryState() == WifiTry::Failed ? wifiTryError() : "") +
         ",\"ha\":{\"set\":" + jsonBool(haSet) + ",\"url\":" + jsonStr(haUrl) + "}" +
         ",\"spotify\":{\"set\":" + jsonBool(spSet) + ",\"user\":" + jsonStr(spUser) +
         ",\"redirect\":" + jsonStr(SPOTIFY_REDIRECT_URI) + "}" +
         ",\"update\":" + updateJson();
  }
  // Setup just finished. iPhones close the sign-in page when the AP changes channel to match the
  // home network, so a reopened page must show the result without logging in again.
  if (wifiJustSetUp())
    j += ",\"finished\":" + wifiJson();
  sendJson(200, j + "}");
}

static void handleCreateAccount()
{
  if (authHasAccount())
    return sendError(409, "An account already exists. Log in instead.");
  String user = server.arg("user"), pass = server.arg("pass");
  user.trim();
  if (user.isEmpty() || user.length() > 32)
    return sendError(400, "Username must be 1 to 32 characters.");
  if (pass.length() < 8 || pass.length() > 64)
    return sendError(400, "Password must be 8 to 64 characters.");
  if (!authCreateAccount(user, pass))
    return sendError(500, "Couldn't save the account.");
  Serial.printf("Web account \"%s\" created\n", user.c_str());
  setSessionCookie(authNewSession());
  sendJson(200, "{\"ok\":true}");
}

static void handleLogin()
{
  if (authLockedOut())
    return sendError(429, "Too many attempts. Wait 30 seconds and try again.");
  String user = server.arg("user");
  user.trim();
  if (!authCheck(user, server.arg("pass")))
    return sendError(401, "Wrong username or password.");
  setSessionCookie(authNewSession());
  sendJson(200, "{\"ok\":true}");
}

static void handleLogout()
{
  authEndSession(sessionToken());
  server.sendHeader("Set-Cookie", "sid=; Path=/; Max-Age=0");
  sendJson(200, "{\"ok\":true}");
}

// Networks from the last scan: one entry per name (strongest signal), strongest first.
static String scanJson(int n)
{
  std::vector<int> order;
  for (int i = 0; i < n; i++)
  {
    const String ssid = WiFi.SSID(i);
    if (ssid.isEmpty())
      continue;   // hidden network
    auto dup = std::find_if(order.begin(), order.end(), [&](int k) { return WiFi.SSID(k) == ssid; });
    if (dup == order.end())
      order.push_back(i);
    else if (WiFi.RSSI(i) > WiFi.RSSI(*dup))
      *dup = i;
  }
  std::sort(order.begin(), order.end(), [](int a, int b) { return WiFi.RSSI(a) > WiFi.RSSI(b); });

  String j = "[";
  for (size_t k = 0; k < order.size(); k++)
  {
    const int i = order[k];
    if (k)
      j += ',';
    j += "{\"ssid\":" + jsonStr(WiFi.SSID(i)) + ",\"secure\":" + jsonBool(WiFi.encryptionType(i) != WIFI_AUTH_OPEN) + "}";
  }
  return j + "]";
}

// GET /api/scan?start=1 starts a scan; then poll GET /api/scan until "scanning" is false.
static String lastScan = "[]";

static void handleScan()
{
  if (!requireLogin())
    return;
  if (server.hasArg("start"))
    wifiScanStart();
  const int n = wifiScanResult();
  if (n >= 0)
  {
    lastScan = scanJson(n);
    wifiScanClear();
  }
  sendJson(200, String("{\"scanning\":") + jsonBool(n == WIFI_SCAN_RUNNING) +
                    ",\"networks\":" + lastScan + "}");
}

static void handleWifiSet()
{
  if (!requireLogin())
    return;
  const String ssid = server.arg("ssid"), pass = server.arg("pass");
  if (ssid.isEmpty() || ssid.length() > 32)
    return sendError(400, "Pick a network.");
  if (!pass.isEmpty() && (pass.length() < 8 || pass.length() > 63))
    return sendError(400, "Wi-Fi passwords are 8 to 63 characters.");
  wifiTry(ssid, pass);
  sendJson(200, "{\"ok\":true}");
}

static void handleWifiStatus()
{
  if (!requireLogin())
    return;
  static const char *const NAMES[] = {"idle", "trying", "ok", "failed"};
  sendJson(200, "{\"state\":\"" + String(NAMES[(int)wifiTryState()]) + "\",\"error\":" +
                    jsonStr(wifiTryError()) + ",\"wifi\":" + wifiJson() + "}");
}

// Home Assistant address + token. Saved only if HA answers with them. An empty token keeps the
// saved one, so the address can be changed without pasting the token again.
static void handleHaSet()
{
  if (!requireLogin())
    return;
  String url = server.arg("url"), token = server.arg("token");
  url.trim();
  token.trim();
  while (url.endsWith("/"))
    url.remove(url.length() - 1);
  if (!url.startsWith("http://") && !url.startsWith("https://"))
    return sendError(400, "The address must start with http:// or https://");
  if (url.length() > 128)
    return sendError(400, "That address is too long.");
  if (token.isEmpty())
  {
    String savedUrl;
    storeGetHa(savedUrl, token);
    if (token.isEmpty())
      return sendError(400, "Paste a long-lived access token.");
  }
  if (!wifiConnected())
    return sendError(400, "The remote isn't connected to Wi-Fi.");

  // Try the address as typed, then the usual fixes: https (a reverse proxy redirecting http to
  // https, which the remote doesn't follow) and HA's default port when none is given. The first
  // that works is saved; if none does, the error is the one for the address as typed.
  const int hostStart = url.indexOf("://") + 3;
  const bool bareHost = url.indexOf(':', hostStart) < 0 && url.indexOf('/', hostStart) < 0;   // no port, no path
  String tries[3];
  int n = 0;
  tries[n++] = url;
  if (url.startsWith("http://"))
    tries[n++] = "https://" + url.substring(7);
  if (bareHost)
    tries[n++] = url + ":8123";

  String version, error;
  bool ok = false;
  for (int i = 0; i < n && !ok; i++)
  {
    String err;
    ok = haTest(tries[i], token, version, err);
    Serial.printf("HA test %s: %s\n", tries[i].c_str(), ok ? "ok" : err.c_str());
    if (ok)
      url = tries[i];
    else if (i == 0)
      error = err;
  }
  if (!ok)
    return sendError(400, error.c_str());
  storeSetHa(url, token);
  Serial.printf("Home Assistant %s saved (%s)\n", url.c_str(), version.c_str());
  sendJson(200, "{\"ok\":true,\"version\":" + jsonStr(version) + "}");
}

// Spotify sign-in, step 1: the Client ID of the user's Spotify app. Replies with the Spotify
// page to open; signing in there ends on an error page whose address goes to step 2.
static void handleSpotifyStart()
{
  if (!requireLogin())
    return;
  String id = server.arg("clientId");
  id.trim();
  bool hex = id.length() == 32;
  for (char c : id)
    hex = hex && isxdigit((uint8_t)c);
  if (!hex)
    return sendError(400, "A Client ID is 32 letters and numbers. Copy it from your Spotify app's settings.");
  sendJson(200, "{\"ok\":true,\"url\":" + jsonStr(spotifyAuthStart(id)) + "}");
}

// Step 2: the address the browser ended up on (it holds the sign-in code).
static void handleSpotifyFinish()
{
  if (!requireLogin())
    return;
  if (!wifiConnected())
    return sendError(400, "The remote isn't connected to Wi-Fi.");
  String user, error;
  if (!spotifyAuthFinish(server.arg("url"), user, error))
    return sendError(400, error.c_str());
  sendJson(200, "{\"ok\":true,\"user\":" + jsonStr(user) + "}");
}

static void handleSpotifyForget()
{
  if (!requireLogin())
    return;
  spotifyForget();
  Serial.println("Spotify disconnected");
  sendJson(200, "{\"ok\":true}");
}

static void handlePassword()
{
  if (!requireLogin())
    return;
  const String current = server.arg("current"), next = server.arg("next");
  if (next.length() < 8 || next.length() > 64)
    return sendError(400, "New password must be 8 to 64 characters.");
  if (authLockedOut())
    return sendError(429, "Too many attempts. Wait 30 seconds and try again.");
  if (!authChangePassword(current, next))
    return sendError(400, "Current password is wrong.");
  sendJson(200, "{\"ok\":true}");
}

// Updates: POST check or install (the job), then poll GET /api/update. All answer with how it's going.
static void handleUpdate(void (*job)())
{
  if (!requireLogin())
    return;
  if (job)
    job();
  sendJson(200, updateJson());
}

static void handleRestart()
{
  if (!requireLogin())
    return;
  sendJson(200, "{\"ok\":true}");
  restartDevice();
}

// Erases everything and restarts into first-time setup.
static void handleReset()
{
  if (!requireLogin())
    return;
  storeEraseAll();
  Serial.println("Factory reset");
  sendJson(200, "{\"ok\":true}");
  restartDevice();
}

// Anything else: send the browser to the settings page. This is what makes phones show the
// "sign in to network" popup when they join the setup AP.
static void handleNotFound()
{
  server.sendHeader("Location", "http://" + server.client().localIP().toString() + "/");
  server.send(302, "text/plain", "");
}

// ---- Setup / loop ----

void portalBegin()
{
  static const char *HEADERS[] = {"Cookie"};
  server.collectHeaders(HEADERS, 1);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/account", HTTP_POST, handleCreateAccount);
  server.on("/api/login", HTTP_POST, handleLogin);
  server.on("/api/logout", HTTP_POST, handleLogout);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.on("/api/wifi", HTTP_POST, handleWifiSet);
  server.on("/api/wifi", HTTP_GET, handleWifiStatus);
  server.on("/api/ha", HTTP_POST, handleHaSet);
  server.on("/api/spotify/start", HTTP_POST, handleSpotifyStart);
  server.on("/api/spotify/finish", HTTP_POST, handleSpotifyFinish);
  server.on("/api/spotify/forget", HTTP_POST, handleSpotifyForget);
  server.on("/api/password", HTTP_POST, handlePassword);
  server.on("/api/update", HTTP_GET, [] { handleUpdate(nullptr); });
  server.on("/api/update/check", HTTP_POST, [] { handleUpdate(updaterCheck); });
  server.on("/api/update/install", HTTP_POST, [] { handleUpdate(updaterInstall); });
  server.on("/api/restart", HTTP_POST, handleRestart);
  server.on("/api/reset", HTTP_POST, handleReset);
  server.onNotFound(handleNotFound);
  server.begin();
}

void portalUpdate()
{
  // DNS only runs with the setup AP: it answers every name with our address (captive portal).
  if (wifiApActive() && !dnsOn)
  {
    dns.setErrorReplyCode(DNSReplyCode::NoError);
    dnsOn = dns.start(53, "*", wifiApIp());
  }
  else if (!wifiApActive() && dnsOn)
  {
    dns.stop();
    dnsOn = false;
  }
  if (dnsOn)
    dns.processNextRequest();
  server.handleClient();
}
