#include "ui/pages/games/flappy_page.h"
#include "ui/pages/games/flappy_game.h"
#include "ui/pages/games/game_screens.h"
#include "ui/layout.h"
#include "ui/widgets/modal.h"
#include "ui/anim/anim.h"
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

enum class State : uint8_t { Ready, Playing, Paused, Crashed, Over };

static State state;
static Game game;
static int best;
static uint32_t lastStep;
static uint32_t pausedAt;                   // ms into the step when the game was paused
static uint32_t crashedAt;

static void saveBest()
{
  if (game.score <= best)
    return;
  best = game.score;
  storeSetBest(BEST_FLAPPY, best);
}

static void step()
{
  if (state == State::Crashed)
  {
    if (!game.fall() && millis() - crashedAt >= CRASH_MS)
      state = State::Over;
    return;
  }
  const int before = game.score;
  const bool alive = game.step();
  if (game.score > before)
    soundTone(1320, 30);
  if (alive)
    return;
  state = State::Crashed;
  crashedAt = millis();
  saveBest();
  soundTone(220, 250);
}

static bool moving() { return state == State::Playing || state == State::Crashed; }
static uint32_t stepMs() { return max(FAST_MS, SLOW_MS - game.score / SPEEDUP_SCORE); }

// Called every frame: steps when it's time, and asks for a redraw when the next step is due.
static void run()
{
  if (!moving())
    return;
  const uint32_t now = millis(), ms = stepMs();
  if (now - lastStep >= ms)
  {
    lastStep += ms;                         // not `now`: a late frame would slow the game down
    if (now - lastStep >= ms)               // held up for long: don't rush to catch up
      lastStep = now;
    step();
  }
  const uint32_t next = stepMs(), at = millis() - lastStep;
  animRequestFrameIn(next > at ? next - at : 0);
}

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

  // Score, top centre, on a dark box as the pipes pass behind it. The bird never gets there.
  const int w = gameScoreWidth(game.score), x = (SCREEN_W - w) / 2;
  d.fillRect(x - 2, BODY_Y, w + 4, GAME_SCORE_H + 1, SSD1306_BLACK);
  gameScoreDraw(game.score, x, BODY_Y);

  d.drawBitmap(Game::BIRD_X, BODY_Y + game.birdY(), game.rising() ? BIRD_WING_DOWN : BIRD_WING_UP,
               Game::BIRD_W, Game::BIRD_H, SSD1306_WHITE);
}

static void draw()
{
  run();
  switch (state)
  {
    case State::Ready:   gameStartDraw("Flappy"); break;   // the full name doesn't fit in large text
    case State::Playing:
    case State::Crashed: drawField(); break;
    case State::Paused:  modalBox({"Paused", "Score: " + String(game.score)}, "Resume"); break;
    case State::Over:    gameOverDraw("Game over", game.score, best); break;
  }
}

// ============================ Page ============================

static void flap()
{
  game.flap();
  soundTone(660, 15);
}

static void pressCentre()
{
  if (state == State::Over)
    game.reset();
  lastStep = millis() - (state == State::Paused ? pausedAt : 0);
  state = State::Playing;
}

static void onButton(Button b)
{
  if (state == State::Playing)
  {
    if (b == BTN_CENTRE || b == BTN_UP)
      flap();
    else if (b == BTN_DOWN)
    {
      state = State::Paused;
      pausedAt = millis() - lastStep;
    }
  }
  else if (b == BTN_CENTRE && state != State::Crashed)
    pressCentre();
}

static void onEnter()
{
  best = storeGetBest(BEST_FLAPPY);
  saveBest();                               // last visit may have been left mid-game with Back
  game.reset();
  state = State::Ready;
}

const Page flappyPage = {"Flappy Bird", draw, onButton, onEnter};
