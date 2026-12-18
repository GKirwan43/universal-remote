#pragma once
#include "drivers/buttons.h"

// A page is one full screen. The header is drawn for it automatically.
struct Page
{
  const char *name;                 // shown top left
  void (*draw)();                   // draw into the body area (y >= BODY_Y) via display()
  void (*onButton)(Button b);       // button press while this page is on top (may be null)
  void (*onEnter)();                // called when the page becomes visible (may be null)
  bool titleOnly = false;           // header: name centred, no back marker or status icons
};
