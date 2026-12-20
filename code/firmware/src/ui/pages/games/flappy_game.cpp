#include "ui/pages/games/flappy_game.h"
#include <Arduino.h>

// In 1/16 px per step. A flap lifts the bird about 7 px.
static constexpr int GRAVITY = 6;
static constexpr int FLAP_V  = -40;
static constexpr int FALL_V  = 48;     // top speed falling

static constexpr int FIRST_PIPE_X = 140;
// The gap's highest and lowest position: clear of the score at the top, and leaves a stump at the bottom.
static constexpr int GAP_MIN_Y = 10;
static constexpr int GAP_MAX_Y = FlappyGame::FIELD_H - FlappyGame::PIPE_GAP - 4;

static_assert(FlappyGame::PIPES * FlappyGame::PIPE_SPACING >= FlappyGame::FIELD_W + FlappyGame::PIPE_W,
              "a pipe that leaves on the left must come back out of sight on the right");

static int randomGap() { return random(GAP_MIN_Y, GAP_MAX_Y + 1); }

void FlappyGame::reset()
{
  for (int i = 0; i < PIPES; i++)
    pipes[i] = {FIRST_PIPE_X + i * PIPE_SPACING, randomGap()};
  y = (FIELD_H - BIRD_H) / 2 * SUB;
  score = 0;
  flap();
}

void FlappyGame::flap() { vy = FLAP_V; }

void FlappyGame::moveBird()
{
  vy = min(vy + GRAVITY, FALL_V);
  y = constrain(y + vy, 0, (FIELD_H - BIRD_H) * SUB);
}

bool FlappyGame::hits(const Pipe &p) const
{
  return p.x < BIRD_X + BIRD_W && p.x + PIPE_W > BIRD_X &&
         (birdY() < p.gapY || birdY() + BIRD_H > p.gapY + PIPE_GAP);
}

bool FlappyGame::step()
{
  moveBird();
  bool hit = onGround();
  for (Pipe &p : pipes)
  {
    const bool ahead = p.x + PIPE_W > BIRD_X;
    p.x -= SCROLL;
    if (ahead && p.x + PIPE_W <= BIRD_X)
      score++;
    if (p.x + PIPE_W <= 0)
      p = {p.x + PIPES * PIPE_SPACING, randomGap()};
    hit = hit || hits(p);
  }
  return !hit;
}

bool FlappyGame::fall()
{
  moveBird();
  return !onGround();
}
