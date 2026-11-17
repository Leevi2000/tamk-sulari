#include <Arduino.h>
#include "src/datahandler.h"
#include "src/network.h"
#include "src/screen.h"
#include "src/keyboard.h"
#include "src/temperature.h"
#include "src/mq3.h"

DataHandler dataHandler;
Network network;
Screen screen;
Keyboard keyboard;
Temperature temperature;
MQ3 mq3;

void setup() {
  // put your setup code here, to run once:
  keyboard = Keyboard();
  temperature.Setup();
  mq3.Setup();
}

void loop() {
  // put your main code here, to run repeatedly:
  keyboard.Update();

  bool confirmed = false;
  char c = keyboard.GetCharacter(confirmed);

  Serial.print(c);
}
    