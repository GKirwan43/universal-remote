#include "ui/pages/games/game_session.h"
#include "ui/anim/anim.h"
#include "store/settings_store.h"
#include <Arduino.h>

void GameSession::saveBest(int score)
{
  if (score <= best)
    return;
  best = score;
  storeSetBest(bestKey, best);
}

void GameSession::enter(int lastScore)
{
  best = storeGetBest(bestKey);
  saveBest(lastScore);
  state = Ready;
}

void GameSession::play()
{
  lastStep = millis() - (state == Paused ? pausedAt : 0);
  state = Playing;
}

bool GameSession::pause()
{
  if (state != Playing)
    return false;
  pausedAt = intoStep();
  state = Paused;
  return true;
}

void GameSession::end(int score)
{
  state = Ending;
  endedAt = millis();
  saveBest(score);
}

bool GameSession::endingFor(uint32_t ms) const { return state == Ending && millis() - endedAt >= ms; }
uint32_t GameSession::intoStep() const { return millis() - lastStep; }

bool GameSession::stepDue(uint32_t stepMs)
{
  const uint32_t now = millis();
  if (!moving() || now - lastStep < stepMs)
    return false;
  lastStep += stepMs;                       // not `now`: a late frame would slow the game down
  if (now - lastStep >= stepMs)             // held up for long: don't rush to catch up
    lastStep = now;
  return true;
}

void GameSession::drawAgainAt(uint32_t ms) const
{
  if (!moving())
    return;
  const uint32_t at = intoStep();
  animRequestFrameIn(ms > at ? ms - at : 0);
}
