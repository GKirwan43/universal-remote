#include "ui/ui.h"
#include "ui/header.h"
#include "drivers/display.h"
#include "drivers/restart.h"
#include "ui/anim/anim.h"
#include "ui/widgets/loader.h"
#include "ui/widgets/modal.h"

UiStatus uiStatus;

static constexpr int MAX_DEPTH = 8;
static const Page *stack[MAX_DEPTH];
static int depth = 0;

const Page *uiPage() { return depth ? stack[depth - 1] : nullptr; }

static void enter(const Page *p)
{
  if (p->onEnter)
    p->onEnter();
}

void uiBegin() { displayBegin(); }

// The one loading screen for starting up and restarting.
static void renderLoading()
{
  auto &d = display();
  d.clearDisplay();
  loaderDraw(true);
  d.display();
}

void uiLoading(uint32_t ms)
{
  const uint32_t from = millis();
  while (millis() - from < ms)
  {
    renderLoading();
    delay(UI_FRAME_MS);
  }
}

void uiSetRoot(const Page *p)
{
  modalClear();
  stack[0] = p;
  depth = 1;
  enter(p);
}

void uiPush(const Page *p)
{
  if (depth >= MAX_DEPTH)
    return;
  stack[depth++] = p;
  enter(p);
}

void uiPop()
{
  if (depth > 1)
    depth--;
}

void uiRender()
{
  animFrameBegin();
  if (restartPending())                             // whatever asked for it, and whatever page is open
    return renderLoading();
  auto &d = display();
  d.clearDisplay();
  if (const Page *p = uiPage())
  {
    const char *solo = p->soloTitle ? p->soloTitle() : nullptr;
    if (solo || p->header == Header::TitleOnly)
      drawHeaderTitle(solo ? solo : p->name);
    else
      drawHeader(p->name, depth > 1 ? &ICON_BACK : nullptr, p->header == Header::Full);
    p->draw();
  }
  modalDraw();
  d.display();
}

void uiHandle(Button b)
{
  if (restartPending())
    return;
  if (modalOpen())
  {
    if (modalHandle(b))
      uiPop();
    return;
  }
  const Page *p = uiPage();
  if (b == BTN_BACK && depth > 1)
  {
    if (!p->onBack || !p->onBack())
      uiPop();
    return;
  }
  if (p)
    if (p->onButton)
      p->onButton(b);
}

bool uiAnimating() { return animFrameActive() || restartPending(); }
bool uiWakeDue() { return animWakeDue(); }
