#include "screen.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>


#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void Screen::AddLine(const char* text, bool isPrintln) {
  if (lineCount >= SCREEN_MAX_LINES) return;
  strncpy(lines[lineCount].text, text, SCREEN_LINE_MAX_LEN - 1);
  lines[lineCount].text[SCREEN_LINE_MAX_LEN - 1] = '\0';
  lines[lineCount].isPrintln = isPrintln;
  lineCount++;
}

void Screen::Print(const char* text) {
  AddLine(text, false);
}

void Screen::Println(const char* text) {
  AddLine(text, true);
}

void Screen::Print(const String& text) {
  AddLine(text.c_str(), false);
}

void Screen::Println(const String& text) {
  AddLine(text.c_str(), true);
}

void Screen::UpdateDisplay() {
  display.clearDisplay();
  display.setCursor(0, 0);

  for (uint8_t i = 0; i < lineCount; i++) {
    if (lines[i].isPrintln) {
      display.println(lines[i].text);
    } else {
      display.print(lines[i].text);
    }
  }

  display.display();
  lineCount = 0;
}

void Screen::Setup() {
  Serial.println("Booting...");

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("SSD1306 init FAILED");
  } else {
    Serial.println("SSD1306 init OK");
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    UpdateDisplay();
  }
}

Screen::Screen() : SDA_PIN(-1), SCL_PIN(-1), lineCount(0) {
}

Screen::Screen(int sdaPin, int sclPin) : SDA_PIN(sdaPin), SCL_PIN(sclPin), lineCount(0) {
    Setup();
}
