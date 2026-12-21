#pragma once
#include "ui/page.h"
#include "ui/status.h"
#include "ui/layout.h"

// Page navigation + rendering. Pages sit on a small stack: push to open a sub-page,
// BTN_BACK pops (the root page stays).
constexpr uint32_t UI_FRAME_MS = 33;   // ~30 fps while something moves

void uiBegin();                     // init the display
void uiLoading(uint32_t ms);        // the loading screen (boxes only, no header) for this long: used while starting up
void uiSetRoot(const Page *p);      // clear the stack and show p
void uiPush(const Page *p);         // open a sub-page
void uiPop();                       // return to the previous page (no-op at the root)
const Page *uiPage();               // page currently on top
void uiRender();                    // clear, draw header + current page + modal (just the loader while restarting), push to screen
void uiHandle(Button b);            // an open modal gets every button; else BTN_BACK pops (unless the page's onBack takes it), the rest go to the page
bool uiAnimating();                 // last render had something moving: call uiRender() again
bool uiWakeDue();                   // a later redraw the last render asked for is due: call uiRender()
