#include "net/spotify_client.h"
#include "store/settings_store.h"
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <ArduinoJson.h>
#include <esp_random.h>
#include <mbedtls/sha256.h>
#include <atomic>

static constexpr const char *ACCOUNTS = "https://accounts.spotify.com";
static constexpr const char *API = "https://api.spotify.com/v1";
static constexpr const char *SCOPES =
    "playlist-read-private playlist-read-collaborative user-read-playback-state user-modify-playback-state";
static constexpr const char *FORM = "application/x-www-form-urlencoded";
static constexpr const char *JSON_TYPE = "application/json";
static constexpr uint16_t CONNECT_MS = 5000;
static constexpr uint16_t REPLY_MS = 8000;
static constexpr uint16_t SETTLE_MS = 500;   // after a command, before reading the player back

static constexpr const char *NOT_SET_UP = "Spotify not set up. Connect it in the web app.";
static constexpr const char *SIGNED_OUT = "Spotify sign-in expired. Connect it again in the web app.";

// ============================ Helpers ============================

static String urlEncode(const String &s)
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

static String randomString(int n)
{
  static const char CHARS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
  String s;
  for (int i = 0; i < n; i++)
    s += CHARS[esp_random() % (sizeof CHARS - 1)];
  return s;
}

static String base64Url(const uint8_t *data, size_t len)
{
  static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
  String o;
  for (size_t i = 0; i < len; i += 3)
  {
    const uint32_t v = (uint32_t)data[i] << 16 | (i + 1 < len ? data[i + 1] << 8 : 0) | (i + 2 < len ? data[i + 2] : 0);
    o += T[(v >> 18) & 63];
    o += T[(v >> 12) & 63];
    if (i + 1 < len)
      o += T[(v >> 6) & 63];
    if (i + 2 < len)
      o += T[v & 63];
  }
  return o;   // no padding, as PKCE wants
}

// The screen font is plain ASCII: accented Latin letters lose their accent, curly quotes and
// dashes become straight ones, anything else becomes "?".
static String toAscii(const char *s)
{
  static const char LATIN1[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy";   // U+00C0..U+00FF
  String o;
  const uint8_t *p = (const uint8_t *)(s ? s : "");
  while (*p)
  {
    uint32_t cp;
    int n;
    if (*p < 0x80) { cp = *p; n = 1; }
    else if ((*p & 0xE0) == 0xC0) { cp = *p & 0x1F; n = 2; }
    else if ((*p & 0xF0) == 0xE0) { cp = *p & 0x0F; n = 3; }
    else { cp = *p & 0x07; n = 4; }
    int k = 1;
    for (; k < n && (p[k] & 0xC0) == 0x80; k++)
      cp = cp << 6 | (p[k] & 0x3F);
    p += k;
    if (k < n)
      cp = '?';                                  // cut short: not valid UTF-8
    if (cp < 0x80)
      o += (char)cp;
    else if (cp >= 0xC0 && cp <= 0xFF)
      o += LATIN1[cp - 0xC0];
    else if (cp == 0x2018 || cp == 0x2019)
      o += '\'';
    else if (cp == 0x201C || cp == 0x201D)
      o += '"';
    else if (cp == 0x2013 || cp == 0x2014)
      o += '-';
    else if (cp == 0x2026)
      o += "...";
    else if (cp >= 0xA0 && cp < 0xC0)
      o += ' ';
    else
      o += '?';
  }
  return o;
}

// Value of `name` in a query string or pasted address ("...?code=abc&state=xyz").
static String queryParam(const String &s, const char *name)
{
  const String key = String(name) + "=";
  int i = 0;
  while ((i = s.indexOf(key, i)) >= 0)
  {
    if (i == 0 || s[i - 1] == '?' || s[i - 1] == '&' || s[i - 1] == '#')
    {
      int end = s.indexOf('&', i);
      if (end < 0)
        end = s.length();
      return s.substring(i + key.length(), end);
    }
    i += key.length();
  }
  return "";
}

static bool ok(int code) { return code >= 200 && code < 300; }

// One HTTPS request. A 200 reply is parsed into `doc` (if given) through `filter` (if given),
// straight off the socket, so only the fields we keep take RAM. A failed reply's body (small)
// goes into `raw`. Returns the HTTP status; < 0 = couldn't connect, -2 = unreadable reply.
static int request(const char *method, const String &url, const String &token, const String &body,
                   const char *contentType, JsonDocument *doc, const JsonDocument *filter, String *raw)
{
  // Client before http: ~HTTPClient calls stop() on it (see ha_client.cpp).
  NetworkClientSecure tls;
  HTTPClient http;
  // TODO: check Spotify's certificate. Like the HA client, this doesn't yet, so someone who
  // controls the network could read the tokens.
  tls.setInsecure();
  http.setTimeout(REPLY_MS);
  http.setConnectTimeout(CONNECT_MS);
  http.useHTTP10(true);   // no chunked replies, so the JSON parser can read the stream as-is
  if (!http.begin(tls, url))
    return -1;
  if (token.length())
    http.addHeader("Authorization", "Bearer " + token);
  if (contentType)
    http.addHeader("Content-Type", contentType);
  if (body.isEmpty() && strcmp(method, "GET") != 0)
    http.addHeader("Content-Length", "0");   // HTTPClient leaves it out; Spotify then answers 411
  const int code = http.sendRequest(method, body);

  int result = code;
  if (code == 200 && doc)
  {
    const DeserializationError e = filter
        ? deserializeJson(*doc, http.getStream(), DeserializationOption::Filter(*filter))
        : deserializeJson(*doc, http.getStream());
    if (e)
    {
      Serial.printf("Spotify %s %s: bad JSON (%s)\n", method, url.c_str(), e.c_str());
      result = -2;
    }
  }
  else if (code >= 300 && raw)
    *raw = http.getString();
  else if (code < 0)
    Serial.printf("Spotify %s %s: %s\n", method, url.c_str(), HTTPClient::errorToString(code).c_str());
  http.end();
  return result;
}

static String errorFor(int code, const String &raw)
{
  if (code == -2)
    return "Spotify sent a reply the remote couldn't read.";
  if (code < 0)
    return "Couldn't reach Spotify.";
  if (code == 401)
    return SIGNED_OUT;
  if (code == 403)
    return raw.indexOf("PREMIUM_REQUIRED") >= 0 ? "Spotify Premium is needed to control playback."
                                                : "Spotify refused that.";
  if (code == 404)
    return raw.indexOf("NO_ACTIVE_DEVICE") >= 0 ? "No Spotify device. Open Spotify on a phone or speaker."
                                                : "Spotify couldn't find that.";
  if (code == 429)
    return "Spotify is busy. Try again in a minute.";
  return "Spotify replied with error " + String(code) + ".";
}

// ============================ Tokens ============================
// Used by the worker only. The website sets dropToken when the account changes.

static String accessToken;
static uint32_t tokenUntil = 0;
static std::atomic<bool> dropToken{false};

static int refreshAccess(String &error)
{
  String client, refresh, user;
  if (!storeGetSpotify(client, refresh, user))
  {
    error = NOT_SET_UP;
    return -1;
  }
  JsonDocument doc;
  String raw;
  const int code = request("POST", String(ACCOUNTS) + "/api/token", "",
                           "grant_type=refresh_token&refresh_token=" + urlEncode(refresh) + "&client_id=" + urlEncode(client),
                           FORM, &doc, nullptr, &raw);
  if (code != 200)
  {
    error = code == 400 ? String(SIGNED_OUT) : errorFor(code, raw);   // 400 invalid_grant: sign-in revoked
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

// A Web API call as the user. Gets a fresh access token when needed and retries once on 401.
static int api(const char *method, const String &path, const String &body, JsonDocument *doc,
               const JsonDocument *filter, String &error)
{
  if (dropToken.exchange(false))
    accessToken = "";
  if (accessToken.isEmpty() || (int32_t)(millis() - tokenUntil) >= 0)
  {
    const int c = refreshAccess(error);
    if (c != 200)
      return c;
  }
  String raw;
  const char *type = body.length() ? JSON_TYPE : nullptr;
  int code = request(method, API + path, accessToken, body, type, doc, filter, &raw);
  if (code == 401)
  {
    const int c = refreshAccess(error);
    if (c != 200)
      return c;
    raw = "";
    code = request(method, API + path, accessToken, body, type, doc, filter, &raw);
  }
  if (!ok(code))
  {
    error = errorFor(code, raw);
    Serial.printf("Spotify %s %s: %d %s\n", method, path.c_str(), code, raw.c_str());
  }
  return code;
}

// ============================ Sign-in ============================

static String authClient, authVerifier, authState;   // the sign-in in progress (lost on restart)

String spotifyAuthStart(const String &clientId)
{
  authClient = clientId;
  authVerifier = randomString(64);
  authState = randomString(16);
  uint8_t hash[32];
  mbedtls_sha256((const uint8_t *)authVerifier.c_str(), authVerifier.length(), hash, 0);
  return String(ACCOUNTS) + "/authorize?response_type=code&client_id=" + urlEncode(clientId) +
         "&scope=" + urlEncode(SCOPES) + "&redirect_uri=" + urlEncode(SPOTIFY_REDIRECT_URI) +
         "&code_challenge_method=S256&code_challenge=" + base64Url(hash, sizeof hash) + "&state=" + authState;
}

bool spotifyAuthFinish(const String &pastedIn, String &user, String &error)
{
  String pasted = pastedIn;
  pasted.trim();
  if (authVerifier.isEmpty())
  {
    error = "Press Connect to Spotify first.";
    return false;
  }
  if (queryParam(pasted, "error").length())
  {
    error = "Spotify sign-in was cancelled. Press Connect to Spotify to try again.";
    return false;
  }
  String code = queryParam(pasted, "code");
  if (code.isEmpty() && pasted.indexOf('=') < 0 && pasted.indexOf('/') < 0)
    code = pasted;                               // just the code on its own
  if (code.isEmpty())
  {
    error = "Paste the whole address of the page Spotify sent you to.";
    return false;
  }
  const String state = queryParam(pasted, "state");
  if (state.length() && state != authState)
  {
    error = "That address is from an older try. Press Connect to Spotify again.";
    return false;
  }

  JsonDocument tok;
  String raw;
  int c = request("POST", String(ACCOUNTS) + "/api/token", "",
                  "grant_type=authorization_code&code=" + urlEncode(code) +
                      "&redirect_uri=" + urlEncode(SPOTIFY_REDIRECT_URI) +
                      "&client_id=" + urlEncode(authClient) + "&code_verifier=" + authVerifier,
                  FORM, &tok, nullptr, &raw);
  if (c != 200)
  {
    Serial.printf("Spotify sign-in: %d %s\n", c, raw.c_str());
    if (raw.indexOf("invalid_grant") >= 0)
      error = "That code has expired or was already used. Press Connect to Spotify again.";
    else if (raw.indexOf("invalid_client") >= 0)
      error = "Spotify doesn't know that Client ID.";
    else if (raw.indexOf("redirect_uri") >= 0)
      error = String("Add ") + SPOTIFY_REDIRECT_URI + " as a Redirect URI in your Spotify app.";
    else
      error = errorFor(c, raw);
    return false;
  }
  const String access = tok["access_token"] | "";
  const String refresh = tok["refresh_token"] | "";

  // Who signed in. Also proves the token works: in Development Mode Spotify refuses accounts
  // that aren't listed under the app's User Management.
  JsonDocument filter, me;
  filter["display_name"] = true;
  filter["id"] = true;
  raw = "";
  c = request("GET", String(API) + "/me", access, "", nullptr, &me, &filter, &raw);
  if (c != 200)
  {
    Serial.printf("Spotify /me: %d %s\n", c, raw.c_str());
    error = c == 403 ? "Spotify refused this account. Add it under User Management in your Spotify app."
                     : errorFor(c, raw);
    return false;
  }
  user = toAscii(me["display_name"] | (me["id"] | "Spotify"));
  storeSetSpotify(authClient, refresh, user);
  dropToken = true;
  authVerifier = "";
  Serial.printf("Spotify account \"%s\" connected\n", user.c_str());
  return true;
}

void spotifyForget()
{
  storeClearSpotify();
  dropToken = true;
}

bool spotifyConfigured()
{
  String client, refresh, user;
  return storeGetSpotify(client, refresh, user);
}

// ============================ Background jobs ============================

static std::atomic<SpJob> state{SpJob::Idle};
static SpCmd jobCmd;
static String jobUri;
static std::vector<SpPlaylist> playlists;   // written only while Busy
static SpPlayer player;
static uint32_t playerAt = 0;
static String jobError;

static int readPlayer(String &error)
{
  JsonDocument filter;
  filter["is_playing"] = true;
  filter["progress_ms"] = true;
  filter["item"]["name"] = true;
  filter["item"]["duration_ms"] = true;
  filter["item"]["artists"][0]["name"] = true;   // [0] = applies to every element
  filter["item"]["show"]["name"] = true;         // podcasts: the show stands in for the artist
  JsonDocument doc;
  const int code = api("GET", "/me/player?additional_types=episode", "", &doc, &filter, error);
  playerAt = millis();
  if (code == 204)                               // nothing loaded on any device
  {
    player = SpPlayer();
    return 200;
  }
  if (code != 200)
    return code;
  JsonVariant item = doc["item"];
  player.active = !item.isNull();
  player.playing = doc["is_playing"] | false;
  player.progressMs = doc["progress_ms"] | 0;
  player.durationMs = item["duration_ms"] | 0;
  player.track = toAscii(item["name"] | "");
  const char *artist = item["artists"][0]["name"] | (const char *)nullptr;
  player.artist = toAscii(artist ? artist : (item["show"]["name"] | ""));
  return 200;
}

static int readPlaylists(String &error)
{
  JsonDocument filter;
  JsonObject pl = filter["items"][0].to<JsonObject>();
  pl["name"] = true;
  pl["uri"] = true;
  pl["items"]["total"] = true;                   // the track count: "tracks" was renamed
  pl["tracks"]["total"] = true;                  // "items" in February 2026, so read either
  JsonDocument doc;
  const int code = api("GET", "/me/playlists?limit=50", "", &doc, &filter, error);
  if (code != 200)
    return code;
  playlists.clear();
  for (JsonObject o : doc["items"].as<JsonArray>())
  {
    const int total = o["items"]["total"] | (o["tracks"]["total"] | -1);
    playlists.push_back({toAscii(o["name"] | ""), o["uri"] | "", total});
  }
  return 200;
}

// Start playback (a playlist, or resume with an empty uri). With no active device, retry on the
// first device Spotify lists (a phone or speaker with Spotify open).
static int play(const String &uri, String &error)
{
  const String body = uri.length() ? "{\"context_uri\":\"" + uri + "\"}" : "";
  const int code = api("PUT", "/me/player/play", body, nullptr, nullptr, error);
  if (code != 404)
    return code;
  JsonDocument filter, doc;
  filter["devices"][0]["id"] = true;
  String ignored;
  if (api("GET", "/me/player/devices", "", &doc, &filter, ignored) != 200)
    return code;
  const String id = doc["devices"][0]["id"] | "";
  if (id.isEmpty())
    return code;
  return api("PUT", "/me/player/play?device_id=" + urlEncode(id), body, nullptr, nullptr, error);
}

static void run()
{
  String error;
  int code = 200;
  switch (jobCmd)
  {
    case SpCmd::Refresh:       break;
    case SpCmd::LoadPlaylists: code = readPlaylists(error); break;
    case SpCmd::Play:          code = play(jobUri, error); break;
    case SpCmd::Resume:        code = play("", error); break;
    case SpCmd::Pause:         code = api("PUT", "/me/player/pause", "", nullptr, nullptr, error); break;
    case SpCmd::Next:          code = api("POST", "/me/player/next", "", nullptr, nullptr, error); break;
    case SpCmd::Previous:      code = api("POST", "/me/player/previous", "", nullptr, nullptr, error); break;
  }
  const bool command = jobCmd != SpCmd::Refresh && jobCmd != SpCmd::LoadPlaylists;
  if (ok(code) && command)
    delay(SETTLE_MS);                            // Spotify takes a moment to show the change
  if (ok(code))
    code = readPlayer(error);

  if (ok(code))
    state = SpJob::Done;
  else
  {
    jobError = error;
    state = SpJob::Failed;
  }
}

static void worker(void *)
{
  run();                  // in its own function so its Strings are freed before the task deletes itself
  vTaskDelete(nullptr);
}

bool spotifyStart(SpCmd cmd, const String &uri)
{
  if (state == SpJob::Busy)
    return false;
  if (!spotifyConfigured())
  {
    jobError = NOT_SET_UP;
    state = SpJob::Failed;
    return true;
  }
  jobCmd = cmd;
  jobUri = uri;
  state = SpJob::Busy;
  // HTTPS needs a deep stack (mbedTLS).
  if (xTaskCreate(worker, "spotify", 12288, nullptr, 1, nullptr) != pdPASS)
  {
    jobError = "Out of memory.";
    state = SpJob::Failed;
  }
  return true;
}

SpJob spotifyJobState() { return state; }
const std::vector<SpPlaylist> &spotifyPlaylists() { return playlists; }
const SpPlayer &spotifyPlayer() { return player; }
uint32_t spotifyPlayerAt() { return playerAt; }
const String &spotifyJobError() { return jobError; }
