#pragma once
#include <stdint.h>
#include "drivers/buttons.h"

enum class Header : uint8_t
{
  Full,                             // back marker, name, Wi-Fi and battery
  NoStatus,                         // without Wi-Fi and battery (the games)
  TitleOnly,                        // just the name, centred
};

// A page is one full screen. The header is drawn for it automatically.
struct Page
{
  const char *name;                 // shown top left
  void (*draw)();                   // draw into the body area (y >= BODY_Y) via display()
  void (*onButton)(Button b);       // button press while this page is on top (may be null)
  void (*onEnter)();                // called when the page becomes visible (may be null)
  Header header = Header::Full;
  bool (*onBack)() = nullptr;       // Back was pressed: true = dealt with here, false = leave the page (may be null)
  const char *(*soloTitle)() = nullptr;   // not null: just this, centred, instead of the header for now (may be null)
};
