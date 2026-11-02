#include <Wire.h>
#include <DFRobot_DHT20.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SDA_PIN 21
#define SCL_PIN 20

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DFRobot_DHT20 dht20;
bool dhtOK = false;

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
}

void loop() {
  float temp = dht20.getTemperature();
  float hum  = dht20.getHumidity() * 100;

  static int counter = 0;
  display.clearDisplay();
  display.setCursor(0, 0);
  display.printf("Temp: %.1f C\n", temp);
  display.printf("Hum:  %.1f %%\n", hum);
  display.print("Counter: ");
  display.println(counter++);
  display.display();

  Serial.printf("Temp: %.2f C   Humidity: %.2f %%\n", temp, hum);
  delay(2000);
}