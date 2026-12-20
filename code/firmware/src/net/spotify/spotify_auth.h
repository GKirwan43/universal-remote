#pragma once
#include <Arduino.h>

// Signing in to Spotify, through the user's own Spotify app (made at developer.spotify.com, which
// needs Premium). It is OAuth "authorization code with PKCE": no client secret is stored, only the
// Client ID and a refresh token. Called by the settings website.
//
// Spotify only accepts plain-http redirects to a loopback address, so the redirect goes to
// SPOTIFY_REDIRECT_URI, which nothing answers: the browser shows an error page whose address
// holds the sign-in code, and the user pastes that address into the settings website.

constexpr const char *SPOTIFY_REDIRECT_URI = "http://127.0.0.1:8888/callback";

// Starts a sign-in for the app with `clientId`. Returns the Spotify page to open.
String spotifyAuthStart(const String &clientId);
// Finishes it with the address (or just the code) the user pasted. Blocks for a few seconds.
// On success the account is saved and `user` is its name; on failure `error` says why, for the user.
bool spotifyAuthFinish(const String &pasted, String &user, String &error);
void spotifyForget();                 // disconnect: deletes the saved sign-in
bool spotifyConfigured();             // signed in
