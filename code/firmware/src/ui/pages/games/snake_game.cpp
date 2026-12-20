#include "ui/pages/games/snake_game.h"
#include <Arduino.h>

static constexpr int START_LEN = 3;

bool SnakeGame::covers(const Cell &c, int count) const
{
  for (int i = 0; i < count; i++)
    if (body[i] == c)
      return true;
  return false;
}

void SnakeGame::placeFood()           // on a random free cell; there must be one
{
  do
    food = {(int8_t)random(COLS), (int8_t)random(ROWS)};
  while (covers(food, len));
}

void SnakeGame::reset()
{
  len = START_LEN;
  for (int i = 0; i <= len; i++)
    body[i] = {(int8_t)(START_LEN + 1 - i), ROWS / 2};
  dir = {1, 0};
  turnCount = 0;
  score = 0;
  placeFood();
}

bool SnakeGame::step()
{
  if (body[0] == food)                // the head has now slid all the way onto it
  {
    score++;
    if (won())                        // no room left
      return false;
    placeFood();
  }
  if (turnCount)
  {
    dir = turns[0];
    turns[0] = turns[1];
    turnCount--;
  }
  const Cell next = {(int8_t)(body[0].x + dir.x), (int8_t)(body[0].y + dir.y)};
  const bool eat = next == food;
  // The tail moves out of the way unless the snake grows.
  if (next.x < 0 || next.x >= COLS || next.y < 0 || next.y >= ROWS || covers(next, eat ? len : len - 1))
    return false;

  memmove(body + 1, body, len * sizeof(Cell));
  body[0] = next;
  if (eat)                            // the old tail stays, as the new last segment
  {
    len++;
    body[len] = body[len - 1];
  }
  return true;
}

void SnakeGame::turn(int8_t x, int8_t y)
{
  if (turnCount == 2)
    return;
  const Cell from = turnCount ? turns[turnCount - 1] : dir;
  if ((x != 0) != (from.x != 0))      // not the same way or straight back
    turns[turnCount++] = {x, y};
}
