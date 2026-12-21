#include "ui/pages/games/blaster_page.h"
#include "ui/pages/games/blaster_draw.h"
#include "ui/pages/games/blaster_game.h"
#include "ui/pages/games/space_music.h"
#include "ui/pages/games/game_session.h"
#include "ui/pages/games/game_screens.h"
#include "store/settings_store.h"

using space::STEP_MS;

static constexpr uint32_t ENDING_MS = 1300; // the end of a round; also so that a late shot doesn't press "Play again"

static GameSession session(BEST_BLASTER);
static BlasterGame game;
static bool letGo;                          // of Centre, since the press that started or resumed: that one doesn't shoot

// ============================ Playing ============================

static void step()
{
  letGo = letGo || !buttonHeld(BTN_CENTRE);
  game.step(buttonHeld(BTN_RIGHT) - buttonHeld(BTN_LEFT), buttonHeld(BTN_DOWN) - buttonHeld(BTN_UP), letGo && buttonHeld(BTN_CENTRE));
  spaceSound(game.takeEvent());
  if (session.state == GameSession::Ending)
  {
    if (session.endingFor(ENDING_MS))
    {
      session.over();
      spaceMusicPlay(SpaceScene::Over);
    }
    return;
  }
  spaceMusicFollow(game.intensity());
  if (!game.over())
    return;
  spaceMusicPlay(SpaceScene::None);
  session.end(game.score);
}

static void draw()
{
  if (session.stepDue(STEP_MS))
    step();
  session.drawAgainAt(STEP_MS);

  switch (session.state)
  {
    case GameSession::Ready:   gameStartDraw("Box Blaster"); break;
    case GameSession::Playing:
    case GameSession::Ending:
      blasterDrawField(game);
      blasterDrawHud(game);
      break;
    case GameSession::Paused:  gamePausedDraw(game.score); break;
    case GameSession::Over:    gameOverDraw(game.lives ? "Time's up" : "Ship destroyed", game.score, session.best); break;
  }
}

// ============================ Page ============================

static bool onBack()                        // pauses; when not playing, it leaves
{
  const bool paused = session.pause();
  if (paused)
    spaceMusicPause();
  else
    spaceMusicStop();
  return paused;
}

static void onButton(Button b)
{
  if (b != BTN_CENTRE || session.state == GameSession::Ending)
    return;
  if (session.state == GameSession::Playing)
  {
    letGo = true;
    game.fire();                            // at once, so that a quick press isn't missed
    return;
  }
  if (session.state == GameSession::Over)
    game.reset();
  spaceMusicPlay(SpaceScene::Blaster);
  if (session.state != GameSession::Paused)
    spaceSound(SpaceEvent::RoundStart);
  letGo = false;
  session.play();
}

static void onEnter()
{
  session.enter(game.score);
  game.reset();
}

const Page blasterPage = {"Box Blaster", draw, onButton, onEnter, Header::NoStatus, onBack};
