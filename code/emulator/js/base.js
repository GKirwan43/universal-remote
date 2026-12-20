// Screen layout (config/board.h, ui/layout.h), buttons, and the C++ / Arduino helpers the ported code uses.
const SCREEN_W = 128, SCREEN_H = 64;
const HEADER_H = 16, BODY_Y = 16, BODY_H = 48;
const FONT_W = 6, FONT_H = 8, FONT_INK_H = 7;
const textWidth = s => s.length * FONT_W - 1;
const millis = () => Math.floor(performance.now());
const constrain = (v, a, b) => Math.max(a, Math.min(b, v));
const idiv = (a, b) => Math.trunc(a / b);
const roundf = v => Math.sign(v) * Math.round(Math.abs(v));

const BTN = { UP: 0, DOWN: 1, LEFT: 2, RIGHT: 3, CENTRE: 4, BACK: 5, NONE: -1 };
