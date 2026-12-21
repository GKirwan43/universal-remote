#pragma once
#include "ui/page.h"
#include "ui/status.h"
#include "ui/layout.h"

// Page navigation + rendering. Pages sit on a small stack: push to open a sub-page,
// BTN_BACK pops (the root page stays).
void uiBegin();                     // init the display
void uiSetRoot(const Page *p);      // clear the stack and show p
void uiPush(const Page *p);         // open a sub-page
void uiPop();                       // return to the previous page (no-op at the root)
const Page *uiPage();               // page currently on top
void uiRender();                    // clear, draw header + current page + modal, push to screen
void uiHandle(Button b);            // an open modal gets every button; else BTN_BACK pops (unless the page's onBack takes it), the rest go to the page
bool uiAnimating();                 // last render had something moving: call uiRender() again
bool uiWakeDue();                   // a later redraw the last render asked for is due: call uiRender()
