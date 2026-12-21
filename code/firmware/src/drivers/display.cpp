#include <Arduino.h>
#include <Wire.h>
#include "drivers/display.h"
#include "config/board.h"

static Adafruit_SSD1306 oled(SCREEN_W, SCREEN_H, &Wire, -1);

Adafruit_SSD1306 &display() { return oled; }

void displayLogBus()
{
  Serial.printf("I2C scan (SDA=%d SCL=%d):", PIN_SDA, PIN_SCL);
  int found = 0;
  for (uint8_t a = 1; a < 127; a++)
  {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0)
    {
      Serial.printf(" 0x%02X", a);
      found++;
    }
  }
  Serial.println(found ? "" : " nothing found: check OLED power (3V3/GND), SDA/SCL wiring and pins");
}

void displayBegin()
{
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);

  // periphBegin = false: Wire is already started above, don't let the library re-init it.
  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false))
  {
    for (;;)                          // keep saying so: USB serial isn't up yet at this point
    {
      Serial.printf("SSD1306 init failed at 0x%02X\n", OLED_ADDR);
      displayLogBus();
      delay(1000);
    }
  }
}
