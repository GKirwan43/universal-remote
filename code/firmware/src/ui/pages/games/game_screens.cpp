#include "ui/pages/games/game_screens.h"
#include "ui/widgets/info.h"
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
