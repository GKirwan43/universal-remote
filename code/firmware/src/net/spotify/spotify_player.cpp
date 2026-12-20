#include "net/spotify/spotify_player.h"
#include "net/spotify/spotify_api.h"
#include "net/ascii.h"
#include <atomic>

static constexpr uint16_t SETTLE_MS = 500;       // after a command, before reading the player back
static constexpr int WAKE_TRIES = 4;             // reads after Resume: a device that was asleep takes longer
static constexpr const char *NOTHING = "Nothing to resume. Start a song in Spotify first.";

// The playlist Spotify's DJ plays from; the same for everyone.
static constexpr const char *DJ_CONTEXT = "spotify:playlist:37i9dQZF1EYkqdzj48dyYq";

static std::atomic<SpJob> state{SpJob::Idle};
static SpCmd jobCmd;
static SpPlayer player;                          // written only while Busy
static uint32_t playerAt = 0;
static String jobError;

// What to show when Spotify is playing something it doesn't name.
static const char *unnamedTrack(const char *type, const char *context)
{
  if (strcmp(type, "ad") == 0)
    return "Advert";
  return strcmp(context, DJ_CONTEXT) == 0 ? "Spotify DJ" : "Playing";
}

static int readPlayer(String &error)
{
  JsonDocument filter, doc;
  filter["is_playing"] = true;
  filter["progress_ms"] = true;
  filter["currently_playing_type"] = true;
  filter["context"]["uri"] = true;
  filter["item"]["name"] = true;
  filter["item"]["duration_ms"] = true;
  filter["item"]["artists"][0]["name"] = true;   // [0] = applies to every element
  filter["item"]["show"]["name"] = true;         // podcasts: the show stands in for the artist
  const int code = spApi("GET", "/me/player?additional_types=episode", error, &doc, &filter);
  if (!spOk(code))
    return code;

  // 204 = nothing loaded on any device: `doc` is empty, which leaves everything at its default.
  const JsonVariant item = doc["item"];
  playerAt = millis();
  player.playing = doc["is_playing"] | false;
  player.active = !item.isNull() || player.playing;   // no item while the DJ talks, or during an ad
  player.progressMs = doc["progress_ms"] | 0;
  player.durationMs = item["duration_ms"] | 0;
  player.track = toAscii(item["name"] | "");
  if (player.active && player.track.isEmpty())
    player.track = unnamedTrack(doc["currently_playing_type"] | "", doc["context"]["uri"] | "");
  player.artist = toAscii(item["artists"][0]["name"] | (item["show"]["name"] | ""));
  return code;
}

// Carry on with the last music. With no active device, retry on the first device Spotify lists
// (a phone or speaker with Spotify open).
static int resume(String &error)
{
  const int code = spApi("PUT", "/me/player/play", error);
  if (code != 404)
    return code;
  JsonDocument filter, doc;
  filter["devices"][0]["id"] = true;
  String ignored;
  spApi("GET", "/me/player/devices", ignored, &doc, &filter);
  const String id = doc["devices"][0]["id"] | "";
  return id.isEmpty() ? code : spApi("PUT", "/me/player/play?device_id=" + spUrlEncode(id), error);
}

static int sendCommand(String &error)
{
  switch (jobCmd)
  {
    case SpCmd::Resume:   return resume(error);
    case SpCmd::Pause:    return spApi("PUT", "/me/player/pause", error);
    case SpCmd::Next:     return spApi("POST", "/me/player/next", error);
    case SpCmd::Previous: return spApi("POST", "/me/player/previous", error);
    default:              return 200;            // Refresh: nothing to send
  }
}

// Runs the job. False = failed, and `error` says why.
static bool run(String &error)
{
  const bool resuming = jobCmd == SpCmd::Resume;
  if (!spOk(sendCommand(error)))
  {
    // Spotify has no error of its own for "nothing to resume", it just turns the request down. Read
    // the player to find out: if nothing is loaded, that was it.
    if (!resuming || (error != SP_REFUSED && error != SP_NOT_FOUND))
      return false;
    const String why = error;
    if (!spOk(readPlayer(error)))
      return false;
    error = player.active ? why : String(NOTHING);
    return player.playing;                       // it was playing already: fine after all
  }

  for (int i = 0; i < (resuming ? WAKE_TRIES : 1); i++)
  {
    if (jobCmd != SpCmd::Refresh)
      delay(SETTLE_MS);                          // Spotify takes a moment to show the change
    if (!spOk(readPlayer(error)))
      return false;
    if (player.active)
      return true;
  }
  error = NOTHING;
  return !resuming;
}

static void worker(void *)
{
  {
    String error;                                // freed before the task deletes itself
    const bool done = run(error);
    jobError = error;
    state = done ? SpJob::Done : SpJob::Failed;
  }
  vTaskDelete(nullptr);
}

bool spotifyStart(SpCmd cmd)
{
  if (state == SpJob::Busy)
    return false;
  jobCmd = cmd;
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
const SpPlayer &spotifyPlayer() { return player; }
uint32_t spotifyPlayerAt() { return playerAt; }
const String &spotifyJobError() { return jobError; }
