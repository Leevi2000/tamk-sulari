#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SDA_PIN 21
#define SCL_PIN 20

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64   // change to 32 if you have a 128x32 display
#define OLED_RESET    -1   // no reset pin wired
#define SCREEN_ADDRESS 0x3C // most common; try 0x3D if this doesn't work

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setup() {
  Serial.begin(115200);
  delay(500);

  // Start I2C on the custom pins (ESP32 order is SDA, SCL)
  Wire.begin(SDA_PIN, SCL_PIN);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("SSD1306 allocation failed - check wiring/address");
    while (true) { delay(1000); }
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Hello, world!");
  display.println("OLED test OK");
  display.display();
}

void loop() {
  static int counter = 0;
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Hello, world!");
  display.print("Counter: ");
  display.println(counter++);
  display.display();
  delay(1000);
}