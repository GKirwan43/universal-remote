#pragma once

// The one way to restart the device (Restart page, updates, website). It happens after a moment, always the
// same one: ui.cpp shows the loading screen meanwhile, and a website reply can still go out.
// Can be called from any task.
void restartDevice();
bool restartPending();
void restartUpdate();               // call every loop
