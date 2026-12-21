#include "ui/pages/games/snake_page.h"
#include "ui/pages/games/snake_game.h"
#include "ui/pages/games/game_session.h"
#include "ui/pages/games/game_screens.h"
#include "ui/layout.h"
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

static GameSession session(BEST_SNAKE);
static SnakeGame game;

static void step()
{
  const int before = game.score;
  const bool alive = game.step();
  if (game.score > before)
    soundTone(1320, 30);
  if (alive)
    return;
  session.end(game.score);
  session.over();
  soundTone(220, 250);
}

static uint32_t stepMs() { return max(FAST_MS, SLOW_MS - game.score * SPEEDUP_MS); }

// The snake moves a cell per step but is drawn gliding there a pixel at a time: how far into the
// current step it is, 0..CELL px.
static int slidePx() { return min<int>(CELL, session.intoStep() * CELL / stepMs()); }

// ============================ Drawing ============================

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
  if (session.stepDue(stepMs()))
    step();
  session.drawAgainAt(((slidePx() + 1) * stepMs() + CELL - 1) / CELL);   // when the snake is due to move a pixel

  switch (session.state)
  {
    case GameSession::Ready:   gameStartDraw("Snake"); break;
    case GameSession::Playing:
    case GameSession::Ending:  drawField(); gameHeaderDraw(game.score); break;
    case GameSession::Paused:  gamePausedDraw(game.score); break;
    case GameSession::Over:    gameOverDraw(game.won() ? "You win!" : "Game over", game.score, session.best); break;
  }
}

// ============================ Page ============================

static bool onBack() { return session.pause(); }   // when not playing, it leaves

static void pressCentre()                 // pauses too
{
  if (session.pause())
    return;
  if (session.state == GameSession::Over)
    game.reset();
  session.play();
}

static void onButton(Button b)
{
  if (b == BTN_CENTRE)
    pressCentre();
  else if (session.state == GameSession::Playing)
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
  session.enter(game.score);
  game.reset();
}

const Page snakePage = {"Snake", draw, onButton, onEnter, Header::NoStatus, onBack};
