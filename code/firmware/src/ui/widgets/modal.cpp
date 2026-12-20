#include "ui/widgets/modal.h"
#include "ui/layout.h"
#include "ui/text.h"
#include "drivers/display.h"

// Layout: the border fills the 128 x 48 px body; three lines of text sit above the OK button.
static constexpr int COLS     = 20;
static constexpr int ROWS     = 3;
static constexpr int LINE_H   = FONT_H + 1;
static constexpr int PAD      = 4;                  // border + gap, on every side
static constexpr int BUTTON_H = 11;
static constexpr int BUTTON_Y = SCREEN_H - PAD - BUTTON_H;
static constexpr int TEXT_Y   = BODY_Y + PAD;
static constexpr int TEXT_H   = ROWS * LINE_H - 1;

static bool showing = false;
static bool closesPage = false;
static String message;
static std::vector<String> lines;
static int top;                                     // first line shown

// Break `message` at spaces into lines of up to COLS characters.
static void wrap()
{
  lines.clear();
  const int len = message.length();
  int i = 0;
  while (i < len)
  {
    int end = min(len, i + COLS);
    if (end < len)
    {
      const int sp = message.lastIndexOf(' ', end);
      if (sp > i)
        end = sp;
    }
    lines.push_back(message.substring(i, end));
    i = end;
    while (i < len && message[i] == ' ')
      i++;
  }
}

void modalShow(const String &text, bool closes)
{
  closesPage = closes;
  if (showing && text == message)                   // same message again: keep the scroll position
    return;
  message = text;
  wrap();
  top = 0;
  showing = true;
}

void modalClear() { showing = false; }

bool modalOpen() { return showing; }

bool modalHandle(Button b)
{
  switch (b)
  {
    case BTN_UP:
      top = max(0, top - 1);
      break;
    case BTN_DOWN:
      top = min(max(0, (int)lines.size() - ROWS), top + 1);
      break;
    case BTN_CENTRE:
    case BTN_BACK:
      showing = false;
      return closesPage;
    default:
      break;
  }
  return false;
}

void modalBox(const std::vector<String> &text, const char *button)
{
  auto &d = display();
  d.fillRect(0, BODY_Y, SCREEN_W, BODY_H, SSD1306_BLACK);
  d.drawRoundRect(0, BODY_Y, SCREEN_W, BODY_H, 3, SSD1306_WHITE);

  int y = TEXT_Y + (ROWS - (int)text.size()) * LINE_H / 2;  // fewer lines: centred
  for (const String &line : text)
  {
    printCentred(line.c_str(), y);
    y += LINE_H;
  }
  d.fillRoundRect(PAD, BUTTON_Y, SCREEN_W - 2 * PAD, BUTTON_H, 2, SSD1306_WHITE);
  printCentred(button, BUTTON_Y + 2, SSD1306_BLACK);
}

void modalDraw()
{
  if (!showing)
    return;
  const int count = lines.size();
  const auto first = lines.begin() + top;
  modalBox({first, first + min(count, ROWS)}, "OK");

  if (count > ROWS)                                         // scroll thumb
  {
    const int thumbH = max(4, TEXT_H * ROWS / count);
    display().drawFastVLine(SCREEN_W - 3, TEXT_Y + (TEXT_H - thumbH) * top / (count - ROWS), thumbH, SSD1306_WHITE);
  }
}
