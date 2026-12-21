#include "net/updater.h"
#include "config/board.h"
#include "config/version.h"
#include "drivers/restart.h"
#include "net/wifi_mgr.h"
#include "store/settings_store.h"
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Update.h>
#include <atomic>

static constexpr const char *RELEASES = "https://github.com/GKirwan43/universal-remote/releases";
static constexpr uint16_t CONNECT_MS = 8000;
static constexpr uint16_t REPLY_MS = 10000;
static constexpr uint32_t STALL_MS = 15000;          // no data for this long: give up on the download

// The root certificates that come with the ESP32 core. Unlike Home Assistant and Spotify, the server
// must prove who it is here: whoever answers decides what runs on the device.
extern const uint8_t CA_START[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t CA_END[] asm("_binary_x509_crt_bundle_end");

static std::atomic<UpdateState> state{UpdateState::Idle};
static std::atomic<int> progress{0};
static String latest;                                // written by the task only while Checking
static String errorText;                             // written by the task only while busy

struct Version { int major, minor, patch; };

// "1.2.3" and nothing else: the text also ends up in the download address.
static bool parseVersion(const String &s, Version &v)
{
  int used = 0;
  return sscanf(s.c_str(), "%d.%d.%d%n", &v.major, &v.minor, &v.patch, &used) == 3 && used == (int)s.length();
}

static bool newer(const Version &a, const Version &b)
{
  if (a.major != b.major)
    return a.major > b.major;
  if (a.minor != b.minor)
    return a.minor > b.minor;
  return a.patch > b.patch;
}

static bool openUrl(HTTPClient &http, NetworkClientSecure &tls, const String &url)
{
  tls.setCACertBundle(CA_START, CA_END - CA_START);
  http.setConnectTimeout(CONNECT_MS);
  http.setTimeout(REPLY_MS);
  return http.begin(tls, url);
}

// .../releases/latest redirects to .../releases/tag/v1.2.3, so there is no page to read and no API limit.
static UpdateState check()
{
  NetworkClientSecure tls;                           // before http: see request() in ha_client.cpp
  HTTPClient http;
  const int code = openUrl(http, tls, String(RELEASES) + "/latest") ? http.GET() : -1;
  if (code < 0)
  {
    errorText = "Couldn't reach GitHub.";
    return UpdateState::Failed;
  }
  const String to = http.getLocation();
  const int tag = to.indexOf("/releases/tag/v");
  if (code != 302 || tag < 0)
  {
    errorText = code == 302 ? String("No release has been published yet.") : "GitHub answered with error " + String(code) + ".";
    return UpdateState::Failed;
  }
  const String found = to.substring(tag + strlen("/releases/tag/v"));
  Version theirs, ours;
  if (!parseVersion(found, theirs) || !parseVersion(FW_VERSION, ours))
  {
    errorText = "The latest release has an odd version number.";
    return UpdateState::Failed;
  }
  latest = found;
  return newer(theirs, ours) ? UpdateState::Available : UpdateState::UpToDate;
}

// Reads the download into the spare app slot. False if it stopped early or couldn't be written.
static bool download(HTTPClient &http, int size)
{
  NetworkClient *in = http.getStreamPtr();
  uint8_t buf[1024];
  int done = 0;
  uint32_t lastData = millis();
  while (done < size)
  {
    const int ready = in->available();
    const int n = ready > 0 ? in->read(buf, min(min(ready, (int)sizeof buf), size - done)) : 0;
    if (n > 0)
    {
      if (Update.write(buf, n) != (size_t)n)
        return false;
      done += n;
      progress = (int64_t)done * 100 / size;
      lastData = millis();
    }
    else if ((!in->connected() && !in->available()) || millis() - lastData > STALL_MS)
      return false;
    else
      delay(2);
  }
  return true;
}

static UpdateState install()
{
  NetworkClientSecure tls;
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);   // GitHub keeps the files on another server
  http.useHTTP10(true);                                     // no chunks: the body is just the file
  const int code = openUrl(http, tls, String(RELEASES) + "/download/v" + latest + "/" + FW_FILE) ? http.GET() : -1;
  const int size = http.getSize();
  if (code != 200 || size <= 0)
  {
    errorText = code < 0      ? "Couldn't reach GitHub."
                : code == 404 ? "That release has no file for this board."
                              : "The download failed.";
    return UpdateState::Failed;
  }
  if (!Update.begin(size))
  {
    errorText = String("Can't install: ") + Update.errorString() + ".";
    return UpdateState::Failed;
  }
  if (!download(http, size))
  {
    errorText = Update.hasError() ? String("Couldn't save the update: ") + Update.errorString() + "."
                                  : String("The download stopped early. Try again.");
    Update.abort();
    return UpdateState::Failed;
  }
  if (!Update.end())                                 // checks the file is whole and made for this chip
  {
    errorText = "The update was damaged. Try again.";
    return UpdateState::Failed;
  }
  restartDevice();
  return UpdateState::Installed;
}

static void worker(void *)
{
  const bool installing = state == UpdateState::Installing;
  if (installing)
    storeSetUpdate(latest);                          // reported on at the next start, also if the power goes now
  const UpdateState result = installing ? install() : check();   // their locals are gone before the task deletes itself
  if (installing && result == UpdateState::Failed)
    storeSetUpdate("");                              // the Updates page says so now
  if (result == UpdateState::Failed)
    Serial.printf("Update %s failed: %s\n", installing ? "install" : "check", errorText.c_str());
  else
    Serial.printf("Update %s ok: %s\n", installing ? "install" : "check", latest.c_str());
  state = result;
  vTaskDelete(nullptr);
}

static void start(UpdateState job)
{
  const char *why = nullptr;
  if (!wifiConnected())
    why = "No Wi-Fi.";
  else
  {
    progress = 0;
    state = job;
    if (xTaskCreate(worker, "update", 12288, nullptr, 1, nullptr) != pdPASS)   // deep stack: mbedTLS
      why = "Out of memory.";
  }
  if (why)
  {
    errorText = why;
    state = UpdateState::Failed;
  }
}

static bool busy()
{
  const UpdateState s = state;
  return s == UpdateState::Checking || s == UpdateState::Installing || s == UpdateState::Installed;
}

void updaterCheck()
{
  if (busy())
    return;
  latest = "";
  start(UpdateState::Checking);
}

void updaterInstall()
{
  if (state == UpdateState::Available)
    start(UpdateState::Installing);
}

UpdateState updaterState() { return state; }

String updaterLatest() { return state == UpdateState::Checking ? String() : latest; }
String updaterError() { return state == UpdateState::Failed ? errorText : String(); }
int updaterProgress() { return progress; }

String updaterBootMessage()
{
  const String wanted = storeGetUpdate();
  if (wanted.isEmpty())
    return "";
  storeSetUpdate("");                                // say it once
  return wanted == FW_VERSION ? "Updated to " + wanted + "." : String("The update failed. Still on ") + FW_VERSION + ".";
}
