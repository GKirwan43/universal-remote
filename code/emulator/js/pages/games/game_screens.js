// What every game starts and ends on (ui/pages/games/game_screens).
const GAME_LINE_H = FONT_H + 2;
const GAME_TEXT_CY = idiv(HEADER_INK_END + INFO_BTN_Y, 2);   // halfway between the header's text and the button

function gameStartDraw(title) {
  const size = textWidth(title) * 2 <= SCREEN_W ? 2 : 1;
  printCentred(title, GAME_TEXT_CY - idiv(FONT_INK_H * size, 2), 1, size);
  infoDraw([], "Start");
}

const gamePausedDraw = score => modalBox(["Paused", `Score: ${score}`], "Resume");

function gameOverDraw(heading, score, best) {
  const y = GAME_TEXT_CY - idiv(2 * GAME_LINE_H + FONT_INK_H, 2);
  [heading, `Score: ${score}`, `Best: ${best}`].forEach((s, i) => printCentred(s, y + i * GAME_LINE_H));
  infoDraw([], "Play again");
}

// The page header while playing: a pause icon, as Back pauses, and the score in the middle.
function gameHeaderClear() {                          // only the icon, for a game with readouts of its own
  display.fillRect(0, 0, SCREEN_W, HEADER_H, 0);      // also what sticks out of the field
  drawBackIcon(ICON_BACK_PAUSE);
}
function gameHeaderDraw(score) {
  gameHeaderClear();
  printCentred(`Score: ${score}`, TEXT_Y);
}

// 3 x 5 characters, smaller than the normal font. One octal digit per row, top row first.
const TINY_DIGIT = [0o75557, 0o26227, 0o71747, 0o71717, 0o55711, 0o74717, 0o74757, 0o71111, 0o75757, 0o75717];
const TINY_LETTER = [                                 // A..Z
  0o25755, 0o65656, 0o34443, 0o65556, 0o74647, 0o74644, 0o34553, 0o55755, 0o72227,
  0o11152, 0o55655, 0o44447, 0o57755, 0o65555, 0o25552, 0o65644, 0o25563, 0o65655,
  0o34216, 0o72222, 0o55557, 0o55552, 0o55775, 0o55255, 0o55222, 0o71247];
const TINY_OTHER = { x: 0o00525, "/": 0o11244, "!": 0o22202 };
const TINY_W = 4, GAME_TINY_H = 5;                   // width includes 1 px of trailing space

function drawTiny(glyph, x, y) {
  for (let i = 0; i < 15; i++)
    if (glyph & (1 << (14 - i))) display.drawPixel(x + i % 3, y + idiv(i, 3), 1);
}

// Tiny text: 0-9, A-Z, x, / and !. (x, y) = top-left.
const tinyGlyph = c => c >= "0" && c <= "9" ? TINY_DIGIT[+c] :
  c >= "A" && c <= "Z" ? TINY_LETTER[c.charCodeAt(0) - 65] : TINY_OTHER[c] || 0;
const gameTinyWidth = text => text.length * TINY_W - 1;
function gameTinyDraw(text, x, y) {
  [...text].forEach((c, i) => drawTiny(tinyGlyph(c), x + i * TINY_W, y));
}
