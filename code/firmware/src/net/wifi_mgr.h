#pragma once
#include <Arduino.h>
#include <IPAddress.h>

// Owns the radio.
//
//  - Until setup is finished (the first network chosen on the website connects): the setup
//    access point "Universal Remote" stays open so a phone can reach the website at 192.168.4.1.
//    Afterwards it closes once no phone has been on it for 30 s (the user leaves when they like).
//  - Network saved: joins it. If it can't for a while, the setup AP comes back so the
//    settings can be fixed; it goes away again a minute after the home network connects.
//
// New credentials are only saved once they have actually connected.

void wifiBegin();
bool wifiUpdate();                  // call every loop; true when something shown on screen changed

// Setup access point
bool wifiApActive();
const char *wifiApSsid();
IPAddress wifiApIp();

// Home network
bool wifiConnected();
String wifiSsid();                  // connected network, else the saved one, else ""
IPAddress wifiIp();
String wifiMac();                   // this device's station MAC, "AA:BB:CC:DD:EE:FF"
void wifiDisconnect();              // drop the connection and stay off (saved network is kept)
void wifiReconnect();               // join the saved network again

// Trying new credentials (from the web page)
enum class WifiTry : uint8_t { Idle, Trying, Ok, Failed };
void wifiTry(const String &ssid, const String &pass);
WifiTry wifiTryState();
bool wifiJustSetUp();               // setup finished this boot and the AP is still up
const char *wifiTryError();         // why the last attempt failed

// Scanning: start one, then poll. Results are read through the Arduino WiFi object.
void wifiScanStart();
int wifiScanResult();               // -1 = running, -2 = none / not started, else the count
void wifiScanClear();
