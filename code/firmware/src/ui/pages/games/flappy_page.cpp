#include "ui/pages/games/flappy_page.h"
#include "ui/pages/games/flappy_game.h"
#include "ui/pages/games/game_session.h"
#include "ui/pages/games/game_screens.h"
#include "ui/layout.h"
#include "drivers/display.h"
#include "drivers/sound.h"
#include "store/settings_store.h"

using Game = FlappyGame;

static constexpr int GROUND_Y = BODY_Y + Game::FIELD_H;   // a line, and a row of moving dashes under it
static_assert(Game::FIELD_W == SCREEN_W && GROUND_Y + 2 == SCREEN_H, "the field and the ground must fill the page body");

// Sending a frame to the screen takes about 25 ms, so FAST_MS must stay above that.
static constexpr int SLOW_MS        = 40;   // time per step: starts here...
static constexpr int FAST_MS        = 30;   // ...and drops by 1 ms per SPEEDUP_SCORE points to this
static constexpr int SPEEDUP_SCORE  = 3;
static constexpr uint32_t CRASH_MS  = 700;  // the crash stays on screen at least this long, so that a late
                                            // flap doesn't press "Play again"

static GameSession session(BEST_FLAPPY);
static Game game;

static void step()
{
  if (session.state == GameSession::Ending)
  {
    if (!game.fall() && session.endingFor(CRASH_MS))
      session.over();
    return;
  }
  const int before = game.score;
  const bool alive = game.step();
  if (game.score > before)
    soundTone(1320, 30);
  if (alive)
    return;
  session.end(game.score);
  soundTone(220, 250);
}

static uint32_t stepMs() { return max(FAST_MS, SLOW_MS - game.score / SPEEDUP_SCORE); }

// ============================ Drawing ============================

static const uint8_t BIRD_WING_UP[]   = {0x3C, 0x7A, 0x8E, 0xFF, 0x7C, 0x38};
static const uint8_t BIRD_WING_DOWN[] = {0x3C, 0x7A, 0xFE, 0x8F, 0x7C, 0x38};
static constexpr int LIP_H = 4;             // the wide end of a pipe, at the gap

static void drawPipe(const Pipe &p)
{
  auto &d = display();
  const int top = BODY_Y + p.gapY, bottom = top + Game::PIPE_GAP;
  for (int x : {p.x + 1, p.x + Game::PIPE_W - 2})
  {
    d.drawFastVLine(x, BODY_Y, p.gapY, SSD1306_WHITE);
    d.drawFastVLine(x, bottom, GROUND_Y - bottom, SSD1306_WHITE);
  }
  d.fillRect(p.x, top - LIP_H, Game::PIPE_W, LIP_H, SSD1306_WHITE);
  d.fillRect(p.x, bottom, Game::PIPE_W, LIP_H, SSD1306_WHITE);
}

static void drawField()
{
  auto &d = display();
  for (const Pipe &p : game.pipes)
    drawPipe(p);

  d.drawFastHLine(0, GROUND_Y, SCREEN_W, SSD1306_WHITE);
  // The dashes follow the pipes. 8 px apart, which divides the pipe spacing, so they never jump.
  static_assert(Game::PIPE_SPACING % 8 == 0, "the dashes would jump when a pipe comes round");
  for (int x = (game.pipes[0].x & 7) - 8; x < SCREEN_W; x += 8)
    d.drawFastHLine(x, GROUND_Y + 1, 4, SSD1306_WHITE);

  d.drawBitmap(Game::BIRD_X, BODY_Y + game.birdY(), game.rising() ? BIRD_WING_DOWN : BIRD_WING_UP,
               Game::BIRD_W, Game::BIRD_H, SSD1306_WHITE);
}

static void draw()
{
  if (session.stepDue(stepMs()))
    step();
  session.drawAgainAt(stepMs());

  switch (session.state)
  {
    case GameSession::Ready:   gameStartDraw("Flappy Bird"); break;
    case GameSession::Playing:
    case GameSession::Ending:  drawField(); gameHeaderDraw(game.score); break;
    case GameSession::Paused:  gamePausedDraw(game.score); break;
    case GameSession::Over:    gameOverDraw("Game over", game.score, session.best); break;
  }
}

// ============================ Page ============================

static void flap()
{
  game.flap();
  soundTone(660, 15);
}

static bool onBack() { return session.pause(); }   // when not playing, it leaves

static void onButton(Button b)
{
  if (session.state == GameSession::Playing)
  {
    if (b == BTN_CENTRE || b == BTN_UP)
      flap();
    else if (b == BTN_DOWN)
      session.pause();
  }
  else if (b == BTN_CENTRE && session.state != GameSession::Ending)
  {
    if (session.state == GameSession::Over)
      game.reset();
    session.play();
  }
}

static void onEnter()
{
  session.enter(game.score);
  game.reset();
}

const Page flappyPage = {"Flappy Bird", draw, onButton, onEnter, Header::NoStatus, onBack};
