#pragma once
#include <Arduino.h>

// The screens every game starts and ends on. Each has one button, which is Centre: the game's own
// onButton() handles it.
//
//   draw():  if (state == State::Ready) gameStartDraw("Snake");
//            if (state == State::Over)  gameOverDraw("Game over", score, best);
//
// Both draw inside the page body only.

void gameStartDraw(const char *title);                            // large title (normal size over 10 characters), "Start"
void gamePausedDraw(int score);                                   // "Paused" and the score in a box, "Resume"
void gameOverDraw(const char *heading, int score, int best);      // heading, score and best in rows, "Play again"

// The page header while playing: a pause icon, as Back pauses (see onBack in ui/page.h), and the score in
// the middle. Draw it after the field.
void gameHeaderDraw(int score);
void gameHeaderClear();                                           // only the icon, for a game with readouts of its own

// Tiny text, 3 x 5 pixels a character: 0-9, A-Z, x, / and !. (x, y) = top-left.
constexpr int GAME_TINY_H = 5;
int gameTinyWidth(const String &text);
void gameTinyDraw(const String &text, int x, int y);
