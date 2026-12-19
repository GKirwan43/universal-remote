#pragma once

// The settings website, on port 80. Reachable at 192.168.4.1 through the setup AP (where every
// address redirects to it, so phones pop it up as a sign-in page), and at the device's own IP
// on the home network.
//
// First visit: create the account. After that: log in, then change settings (Wi-Fi, Home
// Assistant, Spotify, the password) or factory-reset the remote.

void portalBegin();
void portalUpdate();   // call every loop
