#pragma once
#include <Adafruit_SSD1306.h>

// The OLED. Owns I2C and the framebuffer; knows nothing about pages or icons.
void displayBegin();                // init I2C + OLED (halts if the OLED is missing)
void displayLogBus();               // print what is on the I2C bus, so wiring problems are obvious in the serial monitor
Adafruit_SSD1306 &display();
