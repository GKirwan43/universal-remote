#pragma once
#include <Arduino.h>
#include <vector>

// Talking to Home Assistant over its REST API (http(s)://host:8123/api/...), authorised with a
// long-lived access token. The address and token are the ones saved on the settings website.

// Checks that `url` is a Home Assistant server that accepts `token`. Blocks for up to a few
// seconds. On success `version` is HA's version; on failure `error` says why, for the user.
bool haTest(const String &url, const String &token, String &version, String &error);

// ---- Groups ----
// Jobs run on a worker task so the screen keeps animating while HA answers. One at a time:
// start one, then poll haJobState() from the UI.

enum class HaJob : uint8_t { Idle, Busy, Done, Failed };

struct HaGroup
{
  String id;                          // "light.mood_lighting"
  String name;                        // "Mood Lighting"
};

bool haConfigured();                  // an address and token are saved

// Loads every group helper in HA, sorted by name. Read haGroups() once Done.
bool haGroupsStart();
// Turns the entities (comma separated) all off if any of them is on, otherwise all on.
bool haToggleStart(const String &entityIds);
// Both return false if a job is already running.

HaJob haJobState();
const std::vector<HaGroup> &haGroups();
const String &haJobError();           // why the last job Failed, for the user
