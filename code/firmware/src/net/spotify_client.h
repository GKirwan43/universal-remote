#pragma once
#include <Arduino.h>
#include <vector>

// Talking to Spotify's Web API (api.spotify.com) as the user, through their own Spotify app
// (made at developer.spotify.com, which needs Premium). Sign-in is OAuth "authorization code
// with PKCE": no client secret is stored, only the Client ID and a refresh token.
//
// Spotify only accepts plain-http redirects to a loopback address, so the redirect goes to
// SPOTIFY_REDIRECT_URI, which nothing answers: the browser shows an error page whose address
// holds the sign-in code, and the user pastes that address into the settings website.

constexpr const char *SPOTIFY_REDIRECT_URI = "http://127.0.0.1:8888/callback";

// ---- Sign-in (called by the settings website) ----

// Starts a sign-in for the app with `clientId`. Returns the Spotify page to open.
String spotifyAuthStart(const String &clientId);
// Finishes it with the address (or just the code) the user pasted. Blocks for a few seconds.
// On success the account is saved and `user` is its name; on failure `error` says why, for the user.
bool spotifyAuthFinish(const String &pasted, String &user, String &error);
void spotifyForget();                 // disconnect: deletes the saved sign-in

bool spotifyConfigured();             // signed in

// ---- Playback ----
// Jobs run on a worker task so the screen keeps animating while Spotify answers. One at a time:
// start one, then poll spotifyJobState() from the UI. Every job ends by reading the player, so
// spotifyPlayer() is fresh after any Done.

enum class SpJob : uint8_t { Idle, Busy, Done, Failed };
enum class SpCmd : uint8_t { Refresh, LoadPlaylists, Play, Resume, Pause, Next, Previous };

struct SpPlaylist
{
  String name;                        // ASCII only: the screen font has no accents
  String uri;                         // "spotify:playlist:..."
  int tracks;                         // -1 if Spotify didn't say
};

struct SpPlayer
{
  bool active = false;                // something is loaded on a device
  bool playing = false;
  String track, artist;               // ASCII only
  uint32_t progressMs = 0, durationMs = 0;
};

// Refresh: just read the player. LoadPlaylists: the user's playlists too. Play: start the
// playlist `uri` (on the active device, else the first one Spotify knows). The others are the
// transport buttons. Returns false if a job is already running.
bool spotifyStart(SpCmd cmd, const String &uri = "");

SpJob spotifyJobState();
const std::vector<SpPlaylist> &spotifyPlaylists();   // after a LoadPlaylists is Done
const SpPlayer &spotifyPlayer();                     // after any job is Done
uint32_t spotifyPlayerAt();                          // millis() when the player was read
const String &spotifyJobError();                     // why the last job Failed, for the user
