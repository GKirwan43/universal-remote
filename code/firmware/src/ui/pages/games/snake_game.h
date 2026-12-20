#pragma once
#include <stdint.h>

// The rules of Snake, without the screen, sound or clock (see snake_page for those).

struct Cell
{
  int8_t x, y;
  bool operator==(const Cell &o) const { return x == o.x && y == o.y; }
};

struct SnakeGame
{
  static constexpr int COLS = 20, ROWS = 7, CELLS = COLS * ROWS;

  Cell body[CELLS + 1];               // body[0] = head; body[len] = where the tail was before the last step
  int len;
  Cell food;
  int score;

  void reset();
  bool step();                        // move one cell; false = the game is over
  void turn(int8_t x, int8_t y);      // steer from the next step on
  bool won() const { return len == CELLS; }

private:
  Cell dir;                           // direction of the last step
  Cell turns[2];                      // presses waiting for a step each, so a quick U-turn isn't lost
  int turnCount;

  bool covers(const Cell &c, int count) const;   // is one of the first `count` segments on `c`?
  void placeFood();
};
