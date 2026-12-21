#include "ui/pages/games/game_screens.h"
#include "ui/widgets/info.h"
#include "ui/widgets/modal.h"
#include "drivers/display.h"
#include "ui/header.h"
#include "ui/layout.h"
#include "ui/text.h"

static constexpr int TEXT_CY = (HEADER_INK_END + INFO_BUTTON_Y) / 2;   // halfway between the header's text and the button
static constexpr int LINE_H = FONT_H + 2;

static void drawButton(const char *label) { infoDraw(nullptr, 0, label); }   // the same one as the Wi-Fi page

void gameStartDraw(const char *title)
{
  const int size = textWidth(title) * 2 <= SCREEN_W ? 2 : 1;
  printCentred(title, TEXT_CY - FONT_INK_H * size / 2, SSD1306_WHITE, size);
  drawButton("Start");
}

void gamePausedDraw(int score) { modalBox({"Paused", "Score: " + String(score)}, "Resume"); }

void gameOverDraw(const char *heading, int score, int best)
{
  const int y = TEXT_CY - (2 * LINE_H + FONT_INK_H) / 2;
  printCentred(heading, y);
  printCentred(("Score: " + String(score)).c_str(), y + LINE_H);
  printCentred(("Best: " + String(best)).c_str(), y + 2 * LINE_H);
  drawButton("Play again");
}

void gameHeaderClear()
{
  display().fillRect(0, 0, SCREEN_W, HEADER_H, SSD1306_BLACK);   // also what sticks out of the field
  drawBackIcon(ICON_BACK_PAUSE);
}

void gameHeaderDraw(int score)
{
  gameHeaderClear();
  printCentred(("Score: " + String(score)).c_str(), (HEADER_H - FONT_H) / 2);
}

// 3 x 5 characters, smaller than the normal font. One octal digit per row, top row first.
static constexpr uint16_t TINY_DIGIT[] = {075557, 026227, 071747, 071717, 055711,
                                          074717, 074757, 071111, 075757, 075717};
static constexpr uint16_t TINY_LETTER[] = {                // A..Z
  025755, 065656, 034443, 065556, 074647, 074644, 034553, 055755, 072227,
  011152, 055655, 044447, 057755, 065555, 025552, 065644, 025563, 065655,
  034216, 072222, 055557, 055552, 055775, 055255, 055222, 071247};
static constexpr int TINY_W = 4;                         // width includes 1 px of trailing space

static void drawTiny(uint16_t glyph, int x, int y)
{
  for (int i = 0; i < 15; i++)
    if (glyph & (1 << (14 - i)))
      display().drawPixel(x + i % 3, y + i / 3, SSD1306_WHITE);
}

static uint16_t tinyGlyph(char c)
{
  if (c >= '0' && c <= '9') return TINY_DIGIT[c - '0'];
  if (c >= 'A' && c <= 'Z') return TINY_LETTER[c - 'A'];
  switch (c)
  {
    case 'x': return 000525;
    case '/': return 011244;
    case '!': return 022202;
    default:  return 0;
  }
}

int gameTinyWidth(const String &text) { return (int)text.length() * TINY_W - 1; }

void gameTinyDraw(const String &text, int x, int y)
{
  for (int i = 0; i < (int)text.length(); i++)
    drawTiny(tinyGlyph(text[i]), x + i * TINY_W, y);
}
