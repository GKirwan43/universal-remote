#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

// HTTPS requests to Spotify. Only used by the other files in net/spotify.

constexpr const char *SP_ACCOUNTS = "https://accounts.spotify.com";
constexpr const char *SP_API = "https://api.spotify.com/v1";

// Error texts the callers also need to recognise.
constexpr const char *SP_REFUSED = "Spotify refused that.";
constexpr const char *SP_NOT_FOUND = "Spotify couldn't find that.";

inline bool spOk(int code) { return code >= 200 && code < 300; }
String spUrlEncode(const String &s);
String spErrorFor(int code, const String &reply);      // what to tell the user

// One request. `form` is the body, form-encoded; `token` may be empty. `reply` gets the body, and a
// 200 is also parsed into `doc` (if given), keeping only what `filter` (if given) asks for.
// Returns the HTTP status; < 0 = couldn't connect or couldn't read the reply.
int spRequest(const char *method, const String &url, const String &token, const String &form,
              String &reply, JsonDocument *doc = nullptr, const JsonDocument *filter = nullptr);

// A Web API call as the signed-in user. Gets a fresh access token when needed. `error` is set when
// the status isn't 2xx. Called by the worker task only.
int spApi(const char *method, const String &path, String &error,
          JsonDocument *doc = nullptr, const JsonDocument *filter = nullptr);
void spDropToken();                                    // the account changed (safe from any task)
