#include "net/ha_client.h"
#include <HTTPClient.h>
#include <NetworkClientSecure.h>

static constexpr uint16_t TIMEOUT_MS = 5000;

bool haTest(const String &url, const String &token, String &version, String &error)
{
  HTTPClient http;
  NetworkClient plain;
  NetworkClientSecure tls;
  tls.setInsecure();   // home servers usually have self-signed or LAN-only certificates
  http.setTimeout(TIMEOUT_MS);
  http.setConnectTimeout(TIMEOUT_MS);

  // /api/config needs a valid token and includes the version.
  const String endpoint = url + "/api/config";
  const bool ok = url.startsWith("https://") ? http.begin(tls, endpoint) : http.begin(plain, endpoint);
  if (!ok)
  {
    error = "That address isn't valid.";
    return false;
  }
  http.addHeader("Authorization", "Bearer " + token);
  const int code = http.GET();

  if (code == 200)
  {
    const String body = http.getString();
    const int i = body.indexOf("\"version\":\"");
    version = i < 0 ? String() : body.substring(i + 11, body.indexOf('"', i + 11));
  }
  else if (code == 401)
    error = "Home Assistant didn't accept the access token.";
  else if (code < 0)
    error = "Couldn't reach Home Assistant at that address.";
  else
    error = "Home Assistant replied with error " + String(code) + ".";
  http.end();
  return code == 200;
}
