#include "ui/ui.h"
#include "ui/header.h"
#include "drivers/display.h"
#include "ui/anim/anim.h"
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
  auto &d = display();
  animFrameBegin();
  d.clearDisplay();
  if (const Page *p = uiPage())
  {
    if (p->header == Header::TitleOnly)
      drawHeaderTitle(p->name);
    else
      drawHeader(p->name, depth > 1 ? &ICON_BACK : nullptr, p->header == Header::Full);
    p->draw();
  }
  modalDraw();
  d.display();
}

void uiHandle(Button b)
{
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

bool uiAnimating() { return animFrameActive(); }
bool uiWakeDue() { return animWakeDue(); }
