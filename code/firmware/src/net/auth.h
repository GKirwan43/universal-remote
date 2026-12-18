#pragma once
#include <Arduino.h>

// The web settings account: one username + password per device, plus login sessions.
// Passwords are hashed with PBKDF2-HMAC-SHA256 and a random salt before they are stored.

bool authHasAccount();
bool authCreateAccount(const String &user, const String &pass);   // false if one already exists
bool authCheck(const String &user, const String &pass);           // false while locked out after repeated failures
bool authChangePassword(const String &current, const String &next); // false if `current` is wrong
bool authLockedOut();                                              // too many wrong passwords: wait a bit

// Sessions live in RAM only, so a reboot logs everyone out.
String authNewSession();                    // returns the token to put in the cookie
bool authSessionValid(const String &token); // also refreshes its idle timer
void authEndSession(const String &token);
