#include "net/spotify/spotify_api.h"
#include "store/settings_store.h"
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <atomic>

static constexpr uint16_t CONNECT_MS = 5000;
static constexpr uint16_t REPLY_MS = 8000;
static constexpr int BAD_REPLY = -100;           // clear of HTTPClient's own error codes

static constexpr const char *NOT_SET_UP = "Spotify not set up. Connect it in the web app.";
static constexpr const char *SIGNED_OUT = "Spotify sign-in expired. Connect it again in the web app.";

String spUrlEncode(const String &s)
{
  String o;
  for (char c : s)
  {
    if (isalnum((uint8_t)c) || c == '-' || c == '_' || c == '.' || c == '~')
      o += c;
    else
    {
      char buf[4];
      snprintf(buf, sizeof buf, "%%%02X", (uint8_t)c);
      o += buf;
    }
  }
  return o;
}

String spErrorFor(int code, const String &reply)
{
  if (code == BAD_REPLY)
    return "Spotify sent a reply the remote couldn't read.";
  if (code < 0)
    return "Couldn't reach Spotify.";
  if (code == 401)
    return SIGNED_OUT;
  if (code == 403)
    return reply.indexOf("PREMIUM_REQUIRED") >= 0 ? "Spotify Premium is needed to control playback." : SP_REFUSED;
  if (code == 404)
    return reply.indexOf("NO_ACTIVE_DEVICE") >= 0 ? "No Spotify device. Open Spotify on a phone or speaker." : SP_NOT_FOUND;
  if (code == 429)
    return "Spotify is busy. Try again in a minute.";
  return "Spotify replied with error " + String(code) + ".";
}

int spRequest(const char *method, const String &url, const String &token, const String &form,
              String &reply, JsonDocument *doc, const JsonDocument *filter)
{
  // Client before http: ~HTTPClient calls stop() on it (see ha_client.cpp).
  NetworkClientSecure tls;
  HTTPClient http;
  // TODO: check Spotify's certificate. Like the HA client, this doesn't yet, so someone who
  // controls the network could read the tokens.
  tls.setInsecure();
  http.setTimeout(REPLY_MS);
  http.setConnectTimeout(CONNECT_MS);
  if (!http.begin(tls, url))
    return -1;
  if (token.length())
    http.addHeader("Authorization", "Bearer " + token);
  if (form.length())
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  else if (strcmp(method, "GET") != 0)
    http.addHeader("Content-Length", "0");       // HTTPClient leaves it out; Spotify then answers 411

  const int code = http.sendRequest(method, form);
  reply = code > 0 ? http.getString() : HTTPClient::errorToString(code);
  http.end();
  if (!spOk(code))
    Serial.printf("Spotify %s %s: %d %s\n", method, url.c_str(), code, reply.c_str());
  if (code != 200 || !doc)
    return code;

  const DeserializationError e = filter ? deserializeJson(*doc, reply, DeserializationOption::Filter(*filter))
                                        : deserializeJson(*doc, reply);
  if (!e)
    return code;
  Serial.printf("Spotify %s %s: bad JSON (%s)\n", method, url.c_str(), e.c_str());
  return BAD_REPLY;
}

// ============================ As the signed-in user ============================

static String accessToken;                       // worker only; others set dropToken
static uint32_t tokenUntil = 0;
static std::atomic<bool> dropToken{false};

void spDropToken() { dropToken = true; }

static int refreshAccess(String &error)
{
  String client, refresh, user;
  if (!storeGetSpotify(client, refresh, user))
  {
    error = NOT_SET_UP;
    return -1;
  }
  JsonDocument doc;
  String reply;
  const int code = spRequest("POST", String(SP_ACCOUNTS) + "/api/token", "",
                             "grant_type=refresh_token&refresh_token=" + spUrlEncode(refresh) + "&client_id=" + spUrlEncode(client),
                             reply, &doc);
  if (code != 200)
  {
    error = code == 400 ? String(SIGNED_OUT) : spErrorFor(code, reply);   // 400 invalid_grant: sign-in revoked
    return code;
  }
  accessToken = doc["access_token"] | "";
  const int expiresIn = doc["expires_in"] | 3600;
  tokenUntil = millis() + (uint32_t)(expiresIn - 60) * 1000;   // a minute early
  // Spotify may hand out a new refresh token; the old one then stops working.
  const String next = doc["refresh_token"] | "";
  if (next.length() && next != refresh)
    storeSetSpotify(client, next, user);
  return 200;
}

int spApi(const char *method, const String &path, String &error, JsonDocument *doc, const JsonDocument *filter)
{
  if (dropToken.exchange(false))
    accessToken = "";
  bool stale = accessToken.isEmpty() || (int32_t)(millis() - tokenUntil) >= 0;
  String reply;
  int code;
  for (int tries = 0; tries < 2; tries++)
  {
    if (stale)
    {
      const int c = refreshAccess(error);
      if (c != 200)
        return c;
    }
    code = spRequest(method, SP_API + path, accessToken, "", reply, doc, filter);
    stale = code == 401;
    if (!stale && code != BAD_REPLY)             // BAD_REPLY only comes from reads: safe to ask again
      break;
  }
  if (!spOk(code))
    error = spErrorFor(code, reply);
  return code;
}
