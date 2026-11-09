#include <Arduino.h>
#include "src/datahandler.h"
#include "src/network.h"
#include "src/screen.h"
#include "src/keyboard.h"
#include "src/temperature.h"
#include "src/mq3.h"


#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>


DataHandler dataHandler;
Network network;
Screen screen;
Keyboard keyboard;
Temperature temperature;
MQ3 mq3;

// void setup() {
//   // put your setup code here, to run once:
//   keyboard = Keyboard();
// }

#define SDA_PIN 21
#define SCL_PIN 20

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

char currentChar = 0;   // update this yourself; 0 = nothing pressed yet

void updateDisplay() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.print("Key: ");
  if (currentChar) {
    display.println(currentChar);
  } else {
    display.println("-");
  }
  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("Booting...");

  Wire.begin(SDA_PIN, SCL_PIN);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("SSD1306 init FAILED");
  } else {
    Serial.println("SSD1306 init OK");
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    updateDisplay();
  }

  keyboard = Keyboard();
  keyboard.Setup();
}


void loop() {
  // put your main code here, to run repeatedly:
  keyboard.Update();

  bool confirmed = false;
  currentChar = keyboard.GetCharacter(confirmed);

  updateDisplay();

}
    