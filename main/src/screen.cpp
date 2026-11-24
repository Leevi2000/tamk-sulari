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
  lines[lineCount].textSize = textSize;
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

void Screen::SetTextSize(uint8_t size) {
  textSize = size;
  display.setTextSize(size);
}

uint8_t Screen::CharsPerRow() {
  const uint8_t glyphWidthPx = 6; // default Adafruit GFX font: 5px glyph + 1px spacing, at text size 1
  uint8_t size = textSize > 0 ? textSize : 1;
  return SCREEN_WIDTH / (glyphWidthPx * size);
}

void Screen::PrintlnWrapped(const char* text, uint8_t maxCharsPerLine) {
  PrintlnWrapped(String(text), maxCharsPerLine);
}

void Screen::PrintlnWrapped(const String& text, uint8_t maxCharsPerLine) {
  if (maxCharsPerLine == 0) maxCharsPerLine = 1;

  String remaining = text;
  while (remaining.length() > 0) {
    if (remaining.length() <= maxCharsPerLine) {
      Println(remaining);
      return;
    }

    int breakAt = -1;
    for (int i = maxCharsPerLine; i > 0; i--) {
      if (remaining[i] == ' ') {
        breakAt = i;
        break;
      }
    }

    if (breakAt <= 0) {
      // No space to break on (single long word) - hard-split instead of
      // overflowing the row.
      Println(remaining.substring(0, maxCharsPerLine));
      remaining = remaining.substring(maxCharsPerLine);
    } else {
      Println(remaining.substring(0, breakAt));
      remaining = remaining.substring(breakAt + 1);
    }
  }
}

void Screen::PrintlnCentered(const char* text) {
  PrintlnCentered(String(text));
}

void Screen::PrintlnCentered(const String& text) {
  int padding = (int)CharsPerRow() - (int)text.length();
  if (padding <= 0) {
    Println(text);
    return;
  }

  String padded = "";
  for (int i = 0; i < padding / 2; i++) padded += ' ';
  padded += text;
  Println(padded);
}

void Screen::UpdateDisplay() {
  display.clearDisplay();
  display.setCursor(0, 0);

  for (uint8_t i = 0; i < lineCount; i++) {
    display.setTextSize(lines[i].textSize);
    if (lines[i].isPrintln) {
      display.println(lines[i].text);
    } else {
      display.print(lines[i].text);
    }
  }

  display.setTextSize(textSize); // restore the current size for the next frame's wrapping/preview calls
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

Screen::Screen() : SDA_PIN(-1), SCL_PIN(-1), lineCount(0), textSize(2) {
}

Screen::Screen(int sdaPin, int sclPin) : SDA_PIN(sdaPin), SCL_PIN(sclPin), lineCount(0), textSize(2) {
    Setup();
}
