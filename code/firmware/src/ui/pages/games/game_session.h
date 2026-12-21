#pragma once
#include <stdint.h>

// What every game's page keeps besides the game itself: where the visit is, the clock its steps follow, and
// the best score.
//
//   Ready -> Playing <-> Paused
//               '-> Ending -> Over -> Playing ...
//
// Ending is for what still moves once the game is over, such as a crash. It also keeps a late press from
// starting the next game. A game without one calls over() straight after end().
class GameSession
{
public:
  enum State : uint8_t { Ready, Playing, Paused, Ending, Over };

  explicit GameSession(const char *bestKey) : bestKey(bestKey) {}   // see settings_store.h

  State state = Ready;
  int best = 0;

  void enter(int lastScore);                // the page opens. lastScore: of the last visit, as that may have been left while paused
  void play();                              // start or resume
  bool pause();                             // false = it isn't playing
  void end(int score);                      // saves the score if it is the best
  void over() { state = Over; }

  bool moving() const { return state == Playing || state == Ending; }
  bool endingFor(uint32_t ms) const;        // has it been ending for that long?

  // Call these two on every draw. The second asks for the next one, that far into the step.
  bool stepDue(uint32_t stepMs);
  void drawAgainAt(uint32_t ms) const;
  uint32_t intoStep() const;                // ms since the last step

private:
  const char *bestKey;
  uint32_t lastStep = 0;
  uint32_t pausedAt = 0;                    // ms into the step when the game was paused
  uint32_t endedAt = 0;

  void saveBest(int score);
};
