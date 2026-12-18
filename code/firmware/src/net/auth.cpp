#include "net/auth.h"
#include "store/settings_store.h"
#include <esp_random.h>
#include <mbedtls/pkcs5.h>

static constexpr unsigned PBKDF2_ITERATIONS = 10000;
static constexpr int MAX_SESSIONS = 4;
static constexpr uint32_t SESSION_IDLE_MS = 60UL * 60 * 1000;   // log out after an hour idle
static constexpr int MAX_FAILS = 5;
static constexpr uint32_t LOCKOUT_MS = 30 * 1000;

static bool derive(const String &pass, const uint8_t salt[SALT_LEN], uint8_t out[HASH_LEN])
{
  return mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA256,
                                       (const unsigned char *)pass.c_str(), pass.length(),
                                       salt, SALT_LEN, PBKDF2_ITERATIONS, HASH_LEN, out) == 0;
}

// Compare without stopping at the first difference, so timing doesn't leak how much matched.
static bool sameBytes(const uint8_t *a, const uint8_t *b, size_t n)
{
  uint8_t diff = 0;
  for (size_t i = 0; i < n; i++)
    diff |= a[i] ^ b[i];
  return diff == 0;
}

bool authHasAccount() { return storeHasAccount(); }

static String accountUser()
{
  String user;
  uint8_t salt[SALT_LEN], hash[HASH_LEN];
  storeGetAccount(user, salt, hash);
  return user;
}

bool authCreateAccount(const String &user, const String &pass)
{
  if (storeHasAccount())
    return false;
  uint8_t salt[SALT_LEN], hash[HASH_LEN];
  esp_fill_random(salt, SALT_LEN);
  if (!derive(pass, salt, hash))
    return false;
  storeSetAccount(user, salt, hash);
  return true;
}

static int fails = 0;
static uint32_t lockedAt = 0;

bool authLockedOut()
{
  if (fails < MAX_FAILS)
    return false;
  if (millis() - lockedAt >= LOCKOUT_MS)
  {
    fails = 0;
    return false;
  }
  return true;
}

bool authCheck(const String &user, const String &pass)
{
  if (authLockedOut())
    return false;
  String savedUser;
  uint8_t salt[SALT_LEN], hash[HASH_LEN], test[HASH_LEN];
  bool ok = storeGetAccount(savedUser, salt, hash) && derive(pass, salt, test) &&
            sameBytes(hash, test, HASH_LEN) && user == savedUser;
  if (ok)
    fails = 0;
  else if (++fails >= MAX_FAILS)
    lockedAt = millis();
  return ok;
}

bool authChangePassword(const String &current, const String &next)
{
  const String user = accountUser();
  if (!authCheck(user, current))
    return false;
  uint8_t salt[SALT_LEN], hash[HASH_LEN];
  esp_fill_random(salt, SALT_LEN);   // fresh salt with every new password
  if (!derive(next, salt, hash))
    return false;
  storeSetAccount(user, salt, hash);
  return true;
}

// ---- Sessions ----

struct Session
{
  char token[33] = "";   // 32 hex chars, empty = free slot
  uint32_t lastUsed = 0;
};
static Session sessions[MAX_SESSIONS];

static bool expired(const Session &s) { return !s.token[0] || millis() - s.lastUsed > SESSION_IDLE_MS; }

String authNewSession()
{
  // Use a free or expired slot, otherwise replace the least recently used one.
  Session *slot = &sessions[0];
  for (Session &s : sessions)
  {
    if (expired(s)) { slot = &s; break; }
    if (s.lastUsed < slot->lastUsed) slot = &s;
  }
  uint8_t rnd[16];
  esp_fill_random(rnd, sizeof rnd);
  for (int i = 0; i < 16; i++)
    sprintf(slot->token + i * 2, "%02x", rnd[i]);
  slot->lastUsed = millis();
  return String(slot->token);
}

static Session *find(const String &token)
{
  if (token.length() != 32)
    return nullptr;
  for (Session &s : sessions)
    if (!expired(s) && sameBytes((const uint8_t *)s.token, (const uint8_t *)token.c_str(), 32))
      return &s;
  return nullptr;
}

bool authSessionValid(const String &token)
{
  Session *s = find(token);
  if (s)
    s->lastUsed = millis();
  return s != nullptr;
}

void authEndSession(const String &token)
{
  if (Session *s = find(token))
    s->token[0] = 0;
}
