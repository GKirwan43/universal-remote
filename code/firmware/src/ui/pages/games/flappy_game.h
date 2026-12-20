#pragma once
#include <stdint.h>

// The rules of Flappy Bird, without the screen, sound or clock (see flappy_page for those).
// Distances are in pixels of the field; y = 0 is the top and y = FIELD_H the ground.

struct Pipe
{
  int x;                              // left edge
  int gapY;                           // top of the gap
};

struct FlappyGame
{
  static constexpr int FIELD_W = 128, FIELD_H = 46;
  static constexpr int BIRD_X = 24, BIRD_W = 8, BIRD_H = 6;
  static constexpr int PIPE_W = 12, PIPE_GAP = 23, PIPE_SPACING = 56, PIPES = 3;
  static constexpr int SCROLL = 2;    // per step

  Pipe pipes[PIPES];
  int score;

  void reset();                       // the bird starts with a flap
  bool step();                        // move everything on; false = the bird has hit something
  bool fall();                        // after a hit: only the bird moves; false = it's on the ground
  void flap();
  int birdY() const { return y / SUB; }
  bool rising() const { return vy < 0; }

private:
  static constexpr int SUB = 16;      // y and vy are in 1/16 px
  int y, vy;

  void moveBird();
  bool onGround() const { return birdY() >= FIELD_H - BIRD_H; }
  bool hits(const Pipe &p) const;
};
