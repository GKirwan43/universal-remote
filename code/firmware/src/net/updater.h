#pragma once
#include <Arduino.h>

// Firmware updates from the project's GitHub releases, for the Updates page and the settings website.
//
// A release is a tag "v1.2.3" with one file per board (FW_FILE in config/board.h), made by
// .github/workflows/release.yml. The work runs in its own task: start something, then poll updaterState().
// The new version goes into the spare app slot, which only becomes the one that boots once it is complete
// and intact, so a failed install leaves this version running. Settings are kept.
//
// Call these from the main loop only.

enum class UpdateState : uint8_t
{
  Idle,                             // not checked since the device started
  Checking,
  UpToDate,
  Available,                        // updaterLatest() is newer than this version
  Installing,
  Installed,                        // the device restarts by itself in a moment
  Failed,                           // updaterError() says why, for the user
};

void updaterCheck();                // does nothing while busy
void updaterInstall();              // installs updaterLatest(); does nothing unless one is Available
UpdateState updaterState();
String updaterLatest();             // "1.2.3", "" if not known
String updaterError();              // "" unless Failed
int updaterProgress();              // percent, while Installing

// Call once when starting up: how the install before this start went, for the user. "" if there was none.
String updaterBootMessage();
