#include <Arduino.h>

// ESP32-S3 button tester: flashes the onboard LED when any button is pressed.
// Buttons wire between the GPIO and GND (internal pull-up used, pressed = LOW).

// ---- EDIT THESE ----
const int BUTTON_PINS[] = {1, 2, 42, 41, 40, 39}; // GPIOs your buttons are soldered to
const int RGB_LED_PIN = 48;             // DevKitC-1 v1.0 = 48, v1.1 = 38 (WS2812 RGB LED)
// --------------------

const int NUM_BUTTONS = sizeof(BUTTON_PINS) / sizeof(BUTTON_PINS[0]);

void ledOn() { neopixelWrite(RGB_LED_PIN, 0, 40, 0); } // green (R,G,B 0-255)
void ledOff() { neopixelWrite(RGB_LED_PIN, 0, 0, 0); }

void flash(int times)
{
  for (int i = 0; i < times; i++)
  {
    ledOn();
    delay(80);
    ledOff();
    delay(80);
  }
}

void setup()
{
  Serial.begin(115200);
  for (int i = 0; i < NUM_BUTTONS; i++)
    pinMode(BUTTON_PINS[i], INPUT_PULLUP);
  ledOff();
  Serial.println("Button test ready");
}

void loop()
{
  for (int i = 0; i < NUM_BUTTONS; i++)
  {
    if (digitalRead(BUTTON_PINS[i]) == LOW)
    {
      delay(20); // debounce
      if (digitalRead(BUTTON_PINS[i]) == LOW)
      {
        Serial.printf("Button %d (GPIO %d) pressed\n", i + 1, BUTTON_PINS[i]);
        flash(i + 1); // button N flashes N times
        while (digitalRead(BUTTON_PINS[i]) == LOW)
          delay(5); // wait for release
      }
    }
  }
}
