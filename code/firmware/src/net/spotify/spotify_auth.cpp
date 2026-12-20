#include "net/spotify/spotify_auth.h"
#include "net/spotify/spotify_api.h"
#include "net/ascii.h"
#include "store/settings_store.h"
#include <esp_random.h>
#include <mbedtls/sha256.h>

static constexpr const char *SCOPES = "user-read-playback-state user-modify-playback-state";

static String authClient, authVerifier, authState;   // the sign-in in progress (lost on restart)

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

String spotifyAuthStart(const String &clientId)
{
  authClient = clientId;
  authVerifier = randomString(64);
  authState = randomString(16);
  uint8_t hash[32];
  mbedtls_sha256((const uint8_t *)authVerifier.c_str(), authVerifier.length(), hash, 0);
  return String(SP_ACCOUNTS) + "/authorize?response_type=code&client_id=" + spUrlEncode(clientId) +
         "&scope=" + spUrlEncode(SCOPES) + "&redirect_uri=" + spUrlEncode(SPOTIFY_REDIRECT_URI) +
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
  String reply;
  int c = spRequest("POST", String(SP_ACCOUNTS) + "/api/token", "",
                    "grant_type=authorization_code&code=" + spUrlEncode(code) +
                        "&redirect_uri=" + spUrlEncode(SPOTIFY_REDIRECT_URI) +
                        "&client_id=" + spUrlEncode(authClient) + "&code_verifier=" + authVerifier,
                    reply, &tok);
  if (c != 200)
  {
    if (reply.indexOf("invalid_grant") >= 0)
      error = "That code has expired or was already used. Press Connect to Spotify again.";
    else if (reply.indexOf("invalid_client") >= 0)
      error = "Spotify doesn't know that Client ID.";
    else if (reply.indexOf("redirect_uri") >= 0)
      error = String("Add ") + SPOTIFY_REDIRECT_URI + " as a Redirect URI in your Spotify app.";
    else
      error = spErrorFor(c, reply);
    return false;
  }

  // Who signed in. Also proves the token works: in Development Mode Spotify refuses accounts
  // that aren't listed under the app's User Management.
  JsonDocument me;
  c = spRequest("GET", String(SP_API) + "/me", tok["access_token"] | "", "", reply, &me);
  if (c != 200)
  {
    error = c == 403 ? "Spotify refused this account. Add it under User Management in your Spotify app."
                     : spErrorFor(c, reply);
    return false;
  }
  user = toAscii(me["display_name"] | (me["id"] | "Spotify"));
  storeSetSpotify(authClient, tok["refresh_token"] | "", user);
  spDropToken();
  authVerifier = "";
  Serial.printf("Spotify account \"%s\" connected\n", user.c_str());
  return true;
}

void spotifyForget()
{
  storeClearSpotify();
  spDropToken();
}

bool spotifyConfigured()
{
  String client, refresh, user;
  return storeGetSpotify(client, refresh, user);
}
