#pragma once
#include <Adafruit_SSD1306.h>

// Plain text on the screen, on one line.
void printText(const char *s, int x, int y, uint16_t color = SSD1306_WHITE, int size = 1);
void printCentred(const char *s, int y, uint16_t color = SSD1306_WHITE, int size = 1);   // across the screen
