#pragma once
#include <Arduino.h>

// Talking to Home Assistant over its REST API (http(s)://host:8123/api/...), authorised with a
// long-lived access token.

// Checks that `url` is a Home Assistant server that accepts `token`. Blocks for up to a few
// seconds. On success `version` is HA's version; on failure `error` says why, for the user.
bool haTest(const String &url, const String &token, String &version, String &error);
