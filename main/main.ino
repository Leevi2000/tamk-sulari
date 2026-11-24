#include <Arduino.h>
#include "src/datahandler.h"
#include "src/network.h"
#include "src/screen.h"
#include "src/keyboard.h"
#include "src/temperature.h"
#include "src/mq3.h"
#include "src/maintenance.h"
#include "src/led.h"
#include "src/buzzer.h"
#include "src/measureflow.h"
#include <Preferences.h>

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>


DataHandler dataHandler;
Network network;
Screen screen;
Keyboard keyboard;
Temperature temperature;
MQ3 mq3;
Maintenance maintenance;
Led led;
Buzzer buzzer;
MeasureFlow measureFlow;


#define SDA_PIN 21
#define SCL_PIN 20
#define MAINTENANCE_SWITCH_PIN 18


void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  screen = Screen(SDA_PIN, SCL_PIN);
  keyboard = Keyboard();
  keyboard.Setup();
  temperature.Setup();
  mq3.Setup();
  dataHandler.Setup();
  network.Setup(&dataHandler);
  maintenance.Setup(&screen, &keyboard, &mq3, &network, &temperature, MAINTENANCE_SWITCH_PIN);
  led.Setup();
  buzzer.Setup();
  measureFlow.Setup(&screen, &keyboard, &mq3, &temperature, &dataHandler, &led, &buzzer, &network);
}


void loop() {
  keyboard.Update();

  if (maintenance.Update()) {
    return; // maintenance mode owns the keypad/screen for this iteration
  }

  measureFlow.Update();
}
