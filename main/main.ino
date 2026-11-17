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


#define SDA_PIN 21
#define SCL_PIN 20

char currentChar = 0;   // update this yourself; 0 = nothing pressed yet



void setup() {
  Serial.begin(115200);
  
  Wire.begin(SDA_PIN, SCL_PIN);

  screen = Screen(SDA_PIN, SCL_PIN);
  keyboard = Keyboard();
  keyboard.Setup();
  temperature.Setup();
  mq3.Setup();
}


void loop() {
  // put your main code here, to run repeatedly:
  keyboard.Update();
  
  bool confirmed = false;
  currentChar = keyboard.GetCharacter(confirmed);
  screen.Println(String("Current char: ") + currentChar + (confirmed ? " (confirmed)" : ""));
  screen.Println("1234567890");
  screen.Println("ABCDEFGHIJ");

  screen.UpdateDisplay();
}
    