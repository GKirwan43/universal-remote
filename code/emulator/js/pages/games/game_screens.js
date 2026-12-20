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

// 3 x 5 glyphs for the score, smaller than the normal font. One octal digit per row, top row first.
const TINY_SCORE = [0o34216, 0o03443, 0o02552, 0o03444, 0o03563, 0o02020];   // "Score:"
const TINY_DIGIT = [0o75557, 0o26227, 0o71747, 0o71717, 0o55711, 0o74717, 0o74757, 0o71111, 0o75757, 0o75717];
const TINY_W = 4, GAME_SCORE_H = 5;                   // width includes 1 px of trailing space

function drawTiny(glyph, x, y) {
  for (let i = 0; i < 15; i++)
    if (glyph & (1 << (14 - i))) display.drawPixel(x + i % 3, y + idiv(i, 3), 1);
}
const SCORE_LABEL = TINY_SCORE.length + 1;            // characters before the number, with a space

// "Score: 12" in small text, to go over the field while playing. (x, y) = top-left.
const gameScoreWidth = score => (SCORE_LABEL + String(score).length) * TINY_W - 1;
function gameScoreDraw(score, x, y) {
  TINY_SCORE.forEach((g, i) => drawTiny(g, x + i * TINY_W, y));
  [...String(score)].forEach((c, i) => drawTiny(TINY_DIGIT[+c], x + (SCORE_LABEL + i) * TINY_W, y));
}
