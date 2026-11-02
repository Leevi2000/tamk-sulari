#include <Wire.h>
#include <DFRobot_DHT20.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Keypad.h>

#define SDA_PIN 21
#define SCL_PIN 20

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DFRobot_DHT20 dht20;
bool dhtOK = false;

const byte ROWS = 4;
const byte COLS = 3;

// Keypad layout
char keys[ROWS][COLS] = {
  {'1', '2', '3'},
  {'4', '5', '6'},
  {'7', '8', '9'},
  {'*', '0', '#'}
};

// Row pins: row1, row2, row3, row4
byte rowPins[ROWS] = {7, 15, 16, 17};

// Column pins: col1, col2, col3
byte colPins[COLS] = {4, 5, 6};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// --- non-blocking refresh state ---
const unsigned long REFRESH_INTERVAL_MS = 2000;   // how often temp/hum/counter update
unsigned long lastRefresh = 0;

float temp = 0.0f;
float hum  = 0.0f;
int counter = 0;

char lastKey = 0;              // most recent key pressed, 0 = none yet

void updateDisplay() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.printf("Temp: %.1f C\n", temp);
  display.printf("Hum:  %.1f %%\n", hum);
  display.print("Counter: ");
  display.println(counter);

  display.print("Key: ");
  if (lastKey) {
    display.println(lastKey);
  } else {
    display.println("-");
  }

  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(2000);                 // give USB CDC time to enumerate
  Serial.println("Booting...");

  Wire.begin(SDA_PIN, SCL_PIN);
  Serial.println("Wire started");

  // Init OLED first - independent of sensor
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("SSD1306 init FAILED");
  } else {
    Serial.println("SSD1306 init OK");
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("OLED OK");
    display.println("Init DHT20...");
    display.display();
  }

  // Init DHT20 with a timeout instead of infinite retry
  unsigned long start = millis();
  while (dht20.begin() != 0) {
    Serial.println("DHT20 init failed, retrying...");
    if (millis() - start > 5000) {
      Serial.println("DHT20 init TIMED OUT - continuing without it");
      break;
    }
    delay(500);
  }
  dhtOK = true;
  Serial.println("Setup complete");

  Serial.println();
  Serial.println("3x4 keypad test ready. Press a key...");

  // do one immediate reading/draw so the screen isn't blank for the first 2s
  temp = dht20.getTemperature();
  hum  = dht20.getHumidity() * 100;
  lastRefresh = millis();
  updateDisplay();
}

void loop() {
  // --- keypad: polled every loop iteration, never blocked by the sensor/display refresh ---
  char key = keypad.getKey();

  if (key) {
    lastKey = key;
    Serial.print("Key pressed: ");
    Serial.println(key);
    updateDisplay();           // show the key immediately, don't wait for the refresh tick
  }

  // --- sensor + counter: only updated on the refresh interval, non-blocking ---
  unsigned long now = millis();
  if (now - lastRefresh >= REFRESH_INTERVAL_MS) {
    lastRefresh = now;

    temp = dht20.getTemperature();
    hum  = dht20.getHumidity() * 100;
    counter++;

    Serial.printf("Temp: %.2f C   Humidity: %.2f %%\n", temp, hum);

    updateDisplay();
  }
}