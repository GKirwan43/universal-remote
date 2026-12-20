#pragma once

// The screens every game starts and ends on. Each has one button, which is Centre: the game's own
// onButton() handles it. (For "Paused", use modalBox() in ui/widgets/modal.h.)
//
//   draw():  if (state == State::Ready) gameStartDraw("Snake");
//            if (state == State::Over)  gameOverDraw("Game over", score, best);
//
// Both draw inside the page body only.

void gameStartDraw(const char *title);                            // large title (normal size over 10 characters), "Start"
void gameOverDraw(const char *heading, int score, int best);      // heading, score and best in rows, "Play again"
