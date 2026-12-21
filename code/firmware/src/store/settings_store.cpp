#include "store/settings_store.h"
#include <Preferences.h>

static constexpr const char *NS = "remote";   // NVS namespace (max 15 chars)

// Opening read-only fails until the namespace has been written once: treat that as "nothing saved".
static bool openRead(Preferences &p) { return p.begin(NS, true); }

bool storeHasAccount()
{
  Preferences p;
  if (!openRead(p))
    return false;
  bool has = p.isKey("user") && p.getBytesLength("hash") == HASH_LEN;
  p.end();
  return has;
}

bool storeGetAccount(String &user, uint8_t salt[SALT_LEN], uint8_t hash[HASH_LEN])
{
  Preferences p;
  if (!openRead(p))
    return false;
  user = p.getString("user", "");
  bool ok = !user.isEmpty() &&
            p.getBytes("salt", salt, SALT_LEN) == SALT_LEN &&
            p.getBytes("hash", hash, HASH_LEN) == HASH_LEN;
  p.end();
  return ok;
}

void storeSetAccount(const String &user, const uint8_t salt[SALT_LEN], const uint8_t hash[HASH_LEN])
{
  Preferences p;
  p.begin(NS, false);
  p.putString("user", user);
  p.putBytes("salt", salt, SALT_LEN);
  p.putBytes("hash", hash, HASH_LEN);
  p.end();
}

bool storeGetWifi(String &ssid, String &pass)
{
  Preferences p;
  if (!openRead(p))
    return false;
  ssid = p.getString("ssid", "");
  pass = p.getString("wpass", "");
  p.end();
  return !ssid.isEmpty();
}

void storeSetWifi(const String &ssid, const String &pass)
{
  Preferences p;
  p.begin(NS, false);
  p.putString("ssid", ssid);
  p.putString("wpass", pass);
  p.end();
}

bool storeGetHa(String &url, String &token)
{
  Preferences p;
  if (!openRead(p))
    return false;
  url = p.getString("ha_url", "");
  token = p.getString("ha_token", "");
  p.end();
  return !url.isEmpty();
}

void storeSetHa(const String &url, const String &token)
{
  Preferences p;
  p.begin(NS, false);
  p.putString("ha_url", url);
  p.putString("ha_token", token);
  p.end();
}

bool storeGetSpotify(String &clientId, String &refreshToken, String &user)
{
  Preferences p;
  if (!openRead(p))
    return false;
  clientId = p.getString("sp_client", "");
  refreshToken = p.getString("sp_refresh", "");
  user = p.getString("sp_user", "");
  p.end();
  return !clientId.isEmpty() && !refreshToken.isEmpty();
}

void storeSetSpotify(const String &clientId, const String &refreshToken, const String &user)
{
  Preferences p;
  p.begin(NS, false);
  p.putString("sp_client", clientId);
  p.putString("sp_refresh", refreshToken);
  p.putString("sp_user", user);
  p.end();
}

void storeClearSpotify()
{
  Preferences p;
  p.begin(NS, false);
  p.remove("sp_client");
  p.remove("sp_refresh");
  p.remove("sp_user");
  p.end();
}

int storeGetBest(const char *game)
{
  Preferences p;
  if (!openRead(p))
    return 0;
  const int best = p.getInt(game, 0);
  p.end();
  return best;
}

void storeSetBest(const char *game, int score)
{
  Preferences p;
  p.begin(NS, false);
  p.putInt(game, score);
  p.end();
}

String storeGetUpdate()
{
  Preferences p;
  if (!openRead(p))
    return "";
  const String version = p.isKey("update") ? p.getString("update", "") : String();
  p.end();
  return version;
}

void storeSetUpdate(const String &version)
{
  Preferences p;
  p.begin(NS, false);
  if (version.length())
    p.putString("update", version);
  else
    p.remove("update");
  p.end();
}

static int8_t setupDone = -1;   // -1 = not read from flash yet

bool storeSetupDone()
{
  if (setupDone < 0)
  {
    Preferences p;
    setupDone = openRead(p) && p.getBool("setup", false);
    p.end();
  }
  return setupDone;
}

void storeSetSetupDone()
{
  Preferences p;
  p.begin(NS, false);
  p.putBool("setup", true);
  p.end();
  setupDone = 1;
}

void storeEraseAll()
{
  Preferences p;
  p.begin(NS, false);
  p.clear();
  p.end();
  setupDone = 0;
}
