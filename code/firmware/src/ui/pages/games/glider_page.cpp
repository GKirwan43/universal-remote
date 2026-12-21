#include "ui/pages/games/glider_page.h"
#include "ui/pages/games/glider_draw.h"
#include "ui/pages/games/glider_game.h"
#include "ui/pages/games/space_music.h"
#include "ui/pages/games/game_session.h"
#include "ui/pages/games/game_screens.h"
#include "store/settings_store.h"

using space::STEP_MS;

static constexpr uint32_t CRASH_MS = 1300;  // the explosion; also so that a late shot doesn't press "Play again"

static GameSession session(BEST_GLIDER);
static GliderGame game;
static bool letGo;                          // of Centre, since the press that started or resumed: that one doesn't shoot

// ============================ Playing ============================

static uint8_t musicBends()
{
  return game.on(Effect::Boost) << BEND_BOOST | game.on(Effect::Shield) << BEND_SHIELD | game.on(Effect::Rapid) << BEND_RAPID |
         game.on(Effect::Repel) << BEND_REPEL | game.on(Effect::Freeze) << BEND_FREEZE;
}

static void step()
{
  if (session.state == GameSession::Ending)
  {
    game.debris.step(space::STEP_S, 0, 0);
    if (session.endingFor(CRASH_MS))
    {
      session.over();
      spaceMusicPlay(SpaceScene::Over);
    }
    return;
  }
  letGo = letGo || !buttonHeld(BTN_CENTRE);
  const bool alive = game.step(buttonHeld(BTN_DOWN) - buttonHeld(BTN_UP), letGo && buttonHeld(BTN_CENTRE));
  spaceMusicFollow(game.intensity(), musicBends());
  spaceSound(game.takeEvent(), game.coinsNeeded() ? (float)game.coins / game.coinsNeeded() : 0);
  if (alive)
    return;
  spaceMusicPlay(SpaceScene::None);
  session.end(game.score());
}

static void draw()
{
  if (session.stepDue(STEP_MS))
    step();
  session.drawAgainAt(STEP_MS);

  switch (session.state)
  {
    case GameSession::Ready:   gameStartDraw("Glider"); break;
    case GameSession::Playing:
    case GameSession::Ending:
      gliderDrawField(game, session.state == GameSession::Playing);
      gliderDrawHud(game);
      break;
    case GameSession::Paused:  gamePausedDraw(game.score()); break;
    case GameSession::Over:    gameOverDraw("Ship destroyed", game.score(), session.best); break;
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
  if (session.state == GameSession::Playing)
  {
    if (b == BTN_CENTRE)
    {
      letGo = true;
      game.fire();                          // at once, so that a quick press isn't missed
    }
    else if (b == BTN_LEFT)
      onBack();
  }
  else if (b == BTN_CENTRE && session.state != GameSession::Ending)
  {
    if (session.state == GameSession::Over)
      game.reset();
    spaceMusicPlay(SpaceScene::Glider);
    if (session.state != GameSession::Paused)
      spaceSound(SpaceEvent::Launch);
    letGo = false;
    session.play();
  }
}

static void onEnter()
{
  session.enter(game.score());
  game.reset();
  spaceMusicPlay(SpaceScene::Menu);
}

const Page gliderPage = {"Glider", draw, onButton, onEnter, Header::NoStatus, onBack};
