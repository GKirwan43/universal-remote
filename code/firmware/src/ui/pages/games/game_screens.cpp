#include "ui/pages/games/game_screens.h"
#include "ui/widgets/info.h"
#include "ui/widgets/widget.h"
#include "drivers/display.h"
#include "ui/layout.h"
#include "ui/text.h"

static constexpr int TEXT_H = 32;         // the part of the body above the button
static constexpr int LINE_H = FONT_H + 2;

static void drawButton(const char *label) { infoDraw(nullptr, 0, label); }   // the same one as the Wi-Fi page

void gameStartDraw(const char *title)
{
  const int size = textWidth(title) * 2 <= SCREEN_W ? 2 : 1;
  printCentred(title, BODY_Y + (TEXT_H - FONT_INK_H * size) / 2, SSD1306_WHITE, size);
  drawButton("Start");
}

void gameOverDraw(const char *heading, int score, int best)
{
  const int y = BODY_Y + (TEXT_H - 2 * LINE_H - FONT_INK_H) / 2;
  printCentred(heading, y);
  printCentred(("Score: " + String(score)).c_str(), y + LINE_H);
  printCentred(("Best: " + String(best)).c_str(), y + 2 * LINE_H);
  drawButton("Play again");
}

// 3 x 5 glyphs for the score, smaller than the normal font. One octal digit per row, top row first.
static constexpr uint16_t TINY_SCORE[] = {034216, 003443, 002552, 003444, 003563, 002020};   // "Score:"
static constexpr uint16_t TINY_DIGIT[] = {075557, 026227, 071747, 071717, 055711,
                                          074717, 074757, 071111, 075757, 075717};
static constexpr int TINY_W = 4;                         // width includes 1 px of trailing space

static void drawTiny(uint16_t glyph, int x, int y)
{
  for (int i = 0; i < 15; i++)
    if (glyph & (1 << (14 - i)))
      display().drawPixel(x + i % 3, y + i / 3, SSD1306_WHITE);
}

static constexpr int SCORE_LABEL = ITEM_COUNT(TINY_SCORE) + 1;   // characters before the number, with a space

int gameScoreWidth(int score) { return (SCORE_LABEL + (int)String(score).length()) * TINY_W - 1; }

void gameScoreDraw(int score, int x, int y)
{
  for (int i = 0; i < ITEM_COUNT(TINY_SCORE); i++)
    drawTiny(TINY_SCORE[i], x + i * TINY_W, y);
  const String digits(score);
  for (int i = 0; i < (int)digits.length(); i++)
    drawTiny(TINY_DIGIT[digits[i] - '0'], x + (SCORE_LABEL + i) * TINY_W, y);
}
