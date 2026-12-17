#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ESP32-S3 OLED tester for the 0.96" SSD1306 128x64 I2C module (GME12864-11 style).
// Wiring: VCC -> 3V3, GND -> GND, SDA -> SDA_PIN, SCL -> SCL_PIN.

// ---- EDIT THESE ----
const int SDA_PIN = 8;          // ESP32-S3 DevKitC-1 default I2C SDA
const int SCL_PIN = 9;          // ESP32-S3 DevKitC-1 default I2C SCL
const uint8_t OLED_ADDR = 0x3C; // most modules are 0x3C, some 0x3D
// --------------------

const int W = 128, H = 64;
Adafruit_SSD1306 display(W, H, &Wire, -1);

void scanI2C()
{
  Serial.println("Scanning I2C bus...");
  int found = 0;
  for (uint8_t a = 1; a < 127; a++)
  {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0)
    {
      Serial.printf("  device at 0x%02X\n", a);
      found++;
    }
  }
  if (!found)
    Serial.println("  nothing found: check wiring / pins / power");
}

void title(const char *s)
{
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print(s);
  display.display();
  Serial.println(s);
}

void testBorder()
{ // all four corners/edges must be visible: checks the window isn't clipping
  display.clearDisplay();
  display.drawRect(0, 0, W, H, SSD1306_WHITE);
  display.drawRect(2, 2, W - 4, H - 4, SSD1306_WHITE);
  display.drawLine(0, 0, W - 1, H - 1, SSD1306_WHITE);
  display.drawLine(0, H - 1, W - 1, 0, SSD1306_WHITE);
  display.display();
  delay(2000);
}

void testText()
{
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Size 1: Hello OLED!");
  display.setTextSize(2);
  display.println("Size 2");
  display.setTextSize(3);
  display.println("Big");
  display.display();
  delay(2500);
}

void testFill()
{
  display.clearDisplay();
  display.fillRect(0, 0, W, H, SSD1306_WHITE); // look for dead pixels
  display.display();
  delay(1500);
  display.clearDisplay(); // should be fully black
  display.display();
  delay(1000);
  display.fillRect(0, 0, W, H, SSD1306_WHITE);
  display.display();
  display.invertDisplay(true);
  delay(1000);
  display.invertDisplay(false);
}

void testCheckerboard()
{
  display.clearDisplay();
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++)
      if ((x + y) & 1)
        display.drawPixel(x, y, SSD1306_WHITE);
  display.display();
  delay(2000);
}

void testBars()
{ // horizontal then vertical wipe
  for (int x = 0; x < W; x += 4)
  {
    display.clearDisplay();
    display.fillRect(x, 0, 8, H, SSD1306_WHITE);
    display.display();
  }
  for (int y = 0; y < H; y += 2)
  {
    display.clearDisplay();
    display.fillRect(0, y, W, 6, SSD1306_WHITE);
    display.display();
  }
}

void testContrast()
{
  title("Contrast sweep");
  for (int c = 0; c <= 255; c += 5)
  {
    display.ssd1306_command(SSD1306_SETCONTRAST);
    display.ssd1306_command(c);
    delay(15);
  }
  for (int c = 255; c >= 0x8F; c -= 5)
  {
    display.ssd1306_command(SSD1306_SETCONTRAST);
    display.ssd1306_command(c);
    delay(15);
  }
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(0x8F);
}

void testBounce()
{
  float x = 10, y = 10, dx = 2.3, dy = 1.7;
  for (int i = 0; i < 200; i++)
  {
    display.clearDisplay();
    display.fillCircle((int)x, (int)y, 6, SSD1306_WHITE);
    display.display();
    x += dx;
    y += dy;
    if (x < 6 || x > W - 7) dx = -dx;
    if (y < 6 || y > H - 7) dy = -dy;
  }
}

void setup()
{
  Serial.begin(115200);
  delay(1500); // let USB CDC come up
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);
  scanI2C();

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR))
  {
    Serial.printf("SSD1306 init failed at 0x%02X\n", OLED_ADDR);
    for (;;)
      delay(1000);
  }
  Serial.println("SSD1306 init OK");
}

void loop()
{
  title("OLED test starting");
  delay(1000);
  testBorder();
  testText();
  testFill();
  testCheckerboard();
  testBars();
  testContrast();
  testBounce();
}
