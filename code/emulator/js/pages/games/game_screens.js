// What every game starts and ends on (ui/pages/games/game_screens).
const GAME_TEXT_H = 32, GAME_LINE_H = FONT_H + 2;

function gameStartDraw(title) {
  const size = textWidth(title) * 2 <= SCREEN_W ? 2 : 1;
  printCentred(title, BODY_Y + idiv(GAME_TEXT_H - FONT_INK_H * size, 2), 1, size);
  infoDraw([], "Start");
}

function gameOverDraw(heading, score, best) {
  const y = BODY_Y + idiv(GAME_TEXT_H - 2 * GAME_LINE_H - FONT_INK_H, 2);
  [heading, `Score: ${score}`, `Best: ${best}`].forEach((s, i) => printCentred(s, y + i * GAME_LINE_H));
  infoDraw([], "Play again");
}
