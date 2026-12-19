#pragma once
#include "ui/page.h"

// Spotify: the user's playlists (3 rows) above a one-line "now playing" strip. Up/Down move,
// Down past the last playlist selects the strip. Centre on a playlist plays it; Centre on the
// strip opens Now Playing.
extern const Page spotifyPage;

// Now Playing: track, artist, < play/pause >, time and progress. Left/Right = previous/next
// track, Centre = pause/play, Back returns to the list.
extern const Page nowPlayingPage;
