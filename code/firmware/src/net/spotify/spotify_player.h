#pragma once
#include <Arduino.h>

// What Spotify is playing, and the transport buttons (Spotify's Web API).
//
// Jobs run on a worker task so the screen keeps animating while Spotify answers. One at a time:
// start one, then poll spotifyJobState() from the UI. Every job ends by reading the player, so
// spotifyPlayer() is fresh after any Done.

enum class SpJob : uint8_t { Idle, Busy, Done, Failed };
enum class SpCmd : uint8_t { Refresh, Resume, Pause, Next, Previous };

struct SpPlayer
{
  bool active = false;                // something is loaded on a device
  bool playing = false;
  String track, artist;               // ASCII only
  uint32_t progressMs = 0, durationMs = 0;   // durationMs 0 = not known (DJ talking, adverts)
};

// Refresh: just read the player. Resume: carry on with the last music (on the active device, else
// the first one Spotify knows). The others are the transport buttons. Returns false if a job is
// already running.
bool spotifyStart(SpCmd cmd);

SpJob spotifyJobState();
const SpPlayer &spotifyPlayer();                     // after any job is Done
uint32_t spotifyPlayerAt();                          // millis() when the player was read
const String &spotifyJobError();                     // why the last job Failed, for the user
