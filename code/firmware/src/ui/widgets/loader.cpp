#include "ui/widgets/loader.h"
#include "ui/layout.h"
#include "drivers/display.h"

static constexpr int TILES   = 5;
static constexpr int TILE_W  = 12;          // full width when face-on
static constexpr int TILE_H  = 14;
static constexpr int PITCH   = 16;          // centre-to-centre
static constexpr int LABEL_Y = SCREEN_H - FONT_H - 3;

// One tile's cycle is 1024 units: flip to hollow (0-255), rest (256-511), flip to solid (512-767), rest (768-1023).
// Each tile starts 51 units after the previous one, and the whole wave takes 3632 ms to repeat.
static constexpr int CYCLE     = 1024;
static constexpr int STAGGER   = 51;
static constexpr uint32_t PERIOD_MS = 3632;

// cos(i * pi / 32) * 256 for i = 0..16, a quarter wave.
static const int16_t COS_Q[17] = {256, 255, 251, 245, 237, 226, 213, 198, 181, 162, 142, 121, 98, 74, 50, 25, 0};

// cos(pi * ph / 256), result in -256..256.
static int cosPhase(int ph)                 // ph in 0..512
{
  int a = ph / 8;                           // 0..64, units of pi/32
  if (a <= 16) return COS_Q[a];
  if (a <= 32) return -COS_Q[32 - a];
  if (a <= 48) return -COS_Q[a - 32];
  return COS_Q[64 - a];
}

void loaderDraw(const char *label)
{
  auto &d = display();
  const uint32_t t = millis() % PERIOD_MS;
  const int base = (int)(t * 282 / 1000);                     // 1.1 cycles per second, in units
  const int cy = label ? BODY_Y + 20 : BODY_Y + BODY_H / 2;

  for (int i = 0; i < TILES; i++)
  {
    int q = (base - i * STAGGER) % CYCLE;
    if (q < 0)
      q += CYCLE;
    int ph = q < 256 ? q : q < 512 ? 256 : q < 768 ? q - 256 : 512;
    int c = cosPhase(ph);                                       // +: solid face, -: hollow face

    int w = max(1, abs(c) * TILE_W / 256);
    int x = SCREEN_W / 2 + (i - TILES / 2) * PITCH - w / 2;
    int y = cy - TILE_H / 2;
    if (c > 0)
      d.fillRect(x, y, w, TILE_H, SSD1306_WHITE);
    else
      d.drawRect(x, y, max(w, 2), TILE_H, SSD1306_WHITE);
  }

  if (!label)
    return;
  d.setTextSize(1);
  d.setTextWrap(false);
  d.setTextColor(SSD1306_WHITE);
  d.setCursor((SCREEN_W - textWidth(label)) / 2, LABEL_Y);
  d.print(label);
}
