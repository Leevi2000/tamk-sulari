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

bool mq3Calibrated = false;
float lastPpm = -1;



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

  // Test controls: '*' calibrates the MQ3 (sensor should be warmed up and
  // in clean air), '#' takes a measurement using the current calibration.
  bool justMeasured = false;
  if (confirmed && currentChar == '*') {
    screen.Println("Calibrating...");
    screen.UpdateDisplay();
    mq3Calibrated = mq3.Calibrate(temperature.GetTemperatureCelsius());
  } else if (confirmed && currentChar == '#') {
    screen.Println("Measuring...");
    screen.UpdateDisplay();
    bool measureOk = false;
    float ppm = mq3.StartMeasure(measureOk, temperature.GetTemperatureCelsius());
    if (measureOk) lastPpm = ppm;
    justMeasured = true;
  }

  screen.Println(String("Key: ") + currentChar + (confirmed ? " (confirmed)" : ""));
  // Raw ADC straight off the sensor pin, updated every loop with no
  // averaging - watch this while testing to confirm the pin actually sees
  // a live, changing signal before trusting the ppm math at all.
  screen.Println(String("ADC: ") + mq3.GetRawAdc());
  screen.Println(String("Temp: ") + temperature.GetTemperatureCelsius() + "C");
  screen.Println(mq3Calibrated ? String("Alcohol: ") + lastPpm + "ppm" : "* to calibrate");

  screen.UpdateDisplay();

  // Hold the result on screen for a moment instead of it flashing by.
  if (justMeasured) delay(1000);
}
    