#pragma once
#include <Arduino.h>

// Settings that survive reboots and firmware updates, kept in the ESP32's NVS flash
// (a small key-value store; no database needed on a device this size).
//
// The account password is never stored: only a random salt and a PBKDF2 hash of it (see net/auth).
// The Wi-Fi password is stored as-is because the radio needs it to connect.

constexpr size_t SALT_LEN = 16;
constexpr size_t HASH_LEN = 32;

// ---- Web account (one per device) ----
bool storeHasAccount();
bool storeGetAccount(String &user, uint8_t salt[SALT_LEN], uint8_t hash[HASH_LEN]);
void storeSetAccount(const String &user, const uint8_t salt[SALT_LEN], const uint8_t hash[HASH_LEN]);

// ---- Home Wi-Fi ----
bool storeGetWifi(String &ssid, String &pass);
void storeSetWifi(const String &ssid, const String &pass);

// ---- Home Assistant ----
bool storeGetHa(String &url, String &token);         // false if not set up
void storeSetHa(const String &url, const String &token);

// ---- Spotify ----
// The Client ID of the user's own Spotify app, the refresh token from signing in, and the
// account's display name (to show which account is connected).
bool storeGetSpotify(String &clientId, String &refreshToken, String &user);   // false if not connected
void storeSetSpotify(const String &clientId, const String &refreshToken, const String &user);
void storeClearSpotify();                            // disconnect (keeps nothing)

// ---- Games ----
constexpr char BEST_SNAKE[]  = "snake_best";         // one flash key per game (at most 15 characters)
constexpr char BEST_FLAPPY[] = "flappy_best";
constexpr char BEST_GLIDER[] = "glider_best";
constexpr char BEST_BLASTER[] = "blaster_best";
int storeGetBest(const char *game);                  // best score, 0 if never played
void storeSetBest(const char *game, int score);

// ---- Updates ----
String storeGetUpdate();                             // the version an install was started for, "" if none
void storeSetUpdate(const String &version);          // "" = no install to report on

// ---- First-time setup ----
bool storeSetupDone();                               // set when the first Wi-Fi connects (cheap: cached)
void storeSetSetupDone();

// ---- Factory reset ----
void storeEraseAll();                                // account, Wi-Fi, Home Assistant, Spotify, best scores, setup flag
