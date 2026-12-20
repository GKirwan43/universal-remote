#include "ui/pages/games/snake_page.h"
#include "ui/pages/games/snake_game.h"
#include "ui/pages/games/game_screens.h"
#include "ui/layout.h"
#include "ui/widgets/widget.h"
#include "ui/widgets/modal.h"
#include "ui/anim/anim.h"
#include "drivers/display.h"
#include "drivers/sound.h"
#include "store/settings_store.h"

// Cells are CELL px apart with 1 px of that left dark, so the snake's coils don't run into each
// other. The wall is a 1 px frame, 1 px clear of the cells.
static constexpr int CELL     = 6;
static constexpr int INK      = CELL - 1;
static constexpr int FIELD_W  = SnakeGame::COLS * CELL - 1;   // the cells, without the wall
static constexpr int FIELD_H  = SnakeGame::ROWS * CELL - 1;
static constexpr int FIELD_X  = (SCREEN_W - FIELD_W) / 2;
static constexpr int FIELD_Y  = BODY_Y + (BODY_H - FIELD_H) / 2;
static_assert(FIELD_W + 4 <= SCREEN_W && FIELD_H + 4 <= BODY_H, "the field and its wall must fit the page body");

static constexpr int SLOW_MS    = 210;    // time per step: starts here...
static constexpr int FAST_MS    = 110;    // ...and drops by SPEEDUP_MS per food to this
static constexpr int SPEEDUP_MS = 3;

enum class State : uint8_t { Ready, Playing, Paused, Over };

static State state;
static SnakeGame game;
static int best;
static uint32_t lastStep;
static uint32_t pausedAt;                 // ms into the step when the game was paused

static void saveBest()
{
  if (game.score <= best)
    return;
  best = game.score;
  storeSetSnakeBest(best);
}

static void step()
{
  const int before = game.score;
  const bool alive = game.step();
  if (game.score > before)
    soundTone(1320, 30);
  if (alive)
    return;
  state = State::Over;
  saveBest();
  soundTone(220, 250);
}

static uint32_t stepMs() { return max(FAST_MS, SLOW_MS - game.score * SPEEDUP_MS); }

// The snake moves a cell per step but is drawn gliding there a pixel at a time: how far into the
// current step it is, 0..CELL px.
static int slidePx() { return min<int>(CELL, (millis() - lastStep) * CELL / stepMs()); }

// Called every frame: steps when it's time, and asks for a redraw when the snake is due to move a pixel.
static void run()
{
  if (state != State::Playing)
    return;
  const uint32_t now = millis(), ms = stepMs();
  if (now - lastStep >= ms)
  {
    lastStep += ms;                       // not `now`: a late frame would make the snake stutter
    if (now - lastStep >= ms)             // held up for long: don't rush to catch up
      lastStep = now;
    step();
  }
  const uint32_t nextPx = ((slidePx() + 1) * stepMs() + CELL - 1) / CELL, at = millis() - lastStep;
  animRequestFrameIn(nextPx > at ? nextPx - at : 0);
}

// ============================ Drawing ============================

// 3 x 5 glyphs for the score, smaller than the normal font. One octal digit per row, top row first.
static constexpr uint16_t TINY_SCORE[] = {034216, 003443, 002552, 003444, 003563, 002020};   // "Score:"
static constexpr uint16_t TINY_DIGIT[] = {075557, 026227, 071747, 071717, 055711,
                                          074717, 074757, 071111, 075757, 075717};
static constexpr int TINY_W = 4, TINY_H = 5;             // width includes 1 px of trailing space

static void drawTiny(uint16_t glyph, int x, int y)
{
  for (int i = 0; i < 15; i++)
    if (glyph & (1 << (14 - i)))
      display().drawPixel(x + i % 3, y + i / 3, SSD1306_WHITE);
}

// Is cell `c` under (or touching) a score `w` px wide at `x`, along the top of the field?
static bool underScore(const Cell &c, int x, int w)
{
  const int cx = FIELD_X + c.x * CELL;
  return c.y * CELL <= TINY_H && cx + INK >= x && cx <= x + w;
}

// "Score: 12" over the field, top centre. Moves to the top right, then the top left, while the snake or
// the food is there, and hides if all three are taken, so it never covers anything.
static void drawScore()
{
  const String digits(game.score);
  const int label = ITEM_COUNT(TINY_SCORE) + 1;          // and a space
  const int w = (label + (int)digits.length()) * TINY_W - 1;
  for (int x : {(SCREEN_W - w) / 2, FIELD_X + FIELD_W - w, FIELD_X})
  {
    bool taken = underScore(game.food, x, w);
    for (int i = 0; i <= game.len && !taken; i++)
      taken = underScore(game.body[i], x, w);
    if (taken)
      continue;
    for (int i = 0; i < ITEM_COUNT(TINY_SCORE); i++)
      drawTiny(TINY_SCORE[i], x + i * TINY_W, FIELD_Y);
    for (int i = 0; i < (int)digits.length(); i++)
      drawTiny(TINY_DIGIT[digits[i] - '0'], x + (label + i) * TINY_W, FIELD_Y);
    return;
  }
}

struct Point { int x, y; };               // top-left pixel of a cell-sized block

// `px` of the way from a cell to the one next to it.
static Point slide(const Cell &from, const Cell &to, int px)
{
  return {FIELD_X + from.x * CELL + (to.x - from.x) * px, FIELD_Y + from.y * CELL + (to.y - from.y) * px};
}

static Point pointOf(const Cell &c) { return slide(c, c, 0); }

// One straight bar covering two blocks and what's between them.
static void drawBar(const Point &a, const Point &b)
{
  display().fillRect(min(a.x, b.x), min(a.y, b.y), INK + abs(a.x - b.x), INK + abs(a.y - b.y), SSD1306_WHITE);
}

static void drawField()
{
  auto &d = display();
  d.drawRect(FIELD_X - 2, FIELD_Y - 2, FIELD_W + 4, FIELD_H + 4, SSD1306_WHITE);
  drawScore();

  const Point ball = pointOf(game.food);  // first, so the head slides over it
  d.fillCircle(ball.x + INK / 2, ball.y + INK / 2, INK / 2, SSD1306_WHITE);

  // The head slides out of body[1] into body[0], and the tail out of body[len] into the last segment.
  const Cell *body = game.body;
  const int px = slidePx(), last = game.len - 1;
  const Point nose = slide(body[1], body[0], px);
  drawBar(pointOf(body[1]), nose);
  for (int i = 1; i < last; i++)
    drawBar(pointOf(body[i]), pointOf(body[i + 1]));
  drawBar(pointOf(body[last]), slide(body[last + 1], body[last], px));
  d.drawPixel(nose.x + INK / 2, nose.y + INK / 2, SSD1306_BLACK);   // eye
}

static void draw()
{
  run();
  switch (state)
  {
    case State::Ready:   gameStartDraw("Snake"); break;
    case State::Playing: drawField(); break;
    case State::Paused:  modalBox({"Paused", "Score: " + String(game.score)}, "Resume"); break;
    case State::Over:    gameOverDraw(game.won() ? "You win!" : "Game over", game.score, best); break;
  }
}

// ============================ Page ============================

static void pressCentre()
{
  if (state == State::Playing)
  {
    state = State::Paused;
    pausedAt = millis() - lastStep;
    return;
  }
  if (state == State::Over)
    game.reset();
  lastStep = millis() - (state == State::Paused ? pausedAt : 0);
  state = State::Playing;
}

static void onButton(Button b)
{
  if (b == BTN_CENTRE)
    pressCentre();
  else if (state == State::Playing)
    switch (b)
    {
      case BTN_UP:    game.turn(0, -1); break;
      case BTN_DOWN:  game.turn(0, 1);  break;
      case BTN_LEFT:  game.turn(-1, 0); break;
      case BTN_RIGHT: game.turn(1, 0);  break;
      default: break;
    }
}

static void onEnter()
{
  best = storeGetSnakeBest();
  saveBest();                             // last visit may have been left mid-game with Back
  game.reset();
  state = State::Ready;
}

const Page snakePage = {"Snake", draw, onButton, onEnter};
