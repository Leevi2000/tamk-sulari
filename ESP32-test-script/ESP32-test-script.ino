#include <WiFi.h>
#include <Adafruit_NeoPixel.h>

// Most diymore ESP32-S3 boards use GPIO48 for the onboard RGB LED.
// If it doesn't light up, try 38 (second most common).
#define RGB_PIN 48
#define NUM_LEDS 1

Adafruit_NeoPixel pixel(NUM_LEDS, RGB_PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);
  delay(1000); // let USB-CDC come up

  pixel.begin();
  pixel.setBrightness(50); // keep it comfortable to look at
  pixel.show(); // off initially

  Serial.println();
  Serial.println("=== ESP32-S3 Self-Test ===");
  Serial.printf("Chip model:      %s\n", ESP.getChipModel());
  Serial.printf("Chip revision:   %d\n", ESP.getChipRevision());
  Serial.printf("CPU cores:       %d\n", ESP.getChipCores());
  Serial.printf("CPU freq:        %d MHz\n", ESP.getCpuFreqMHz());
  Serial.printf("Flash size:      %d bytes\n", ESP.getFlashChipSize());
  Serial.printf("PSRAM size:      %d bytes\n", ESP.getPsramSize());
  Serial.printf("Free heap:       %d bytes\n", ESP.getFreeHeap());
  Serial.printf("SDK version:     %s\n", ESP.getSdkVersion());
  Serial.println("===========================");

  // WiFi scan — pure radio test, no peripherals needed
  Serial.println("Scanning WiFi networks...");
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);

  int n = WiFi.scanNetworks();
  if (n == 0) {
    Serial.println("No networks found.");
  } else {
    Serial.printf("%d networks found:\n", n);
    for (int i = 0; i < n; i++) {
      Serial.printf("  %2d: %-30s RSSI:%4d  Ch:%2d  %s\n",
                    i + 1,
                    WiFi.SSID(i).c_str(),
                    WiFi.RSSI(i),
                    WiFi.channel(i),
                    WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "open" : "secured");
    }
  }
  Serial.println("===========================");
  Serial.println("Starting RGB cycle + heartbeat...");
}

void loop() {
  static uint8_t stage = 0;
  static uint32_t count = 0;

  switch (stage) {
    case 0: pixel.setPixelColor(0, pixel.Color(255, 0, 0)); Serial.println("LED: RED");   break;
    case 1: pixel.setPixelColor(0, pixel.Color(0, 255, 0)); Serial.println("LED: GREEN"); break;
    case 2: pixel.setPixelColor(0, pixel.Color(0, 0, 255)); Serial.println("LED: BLUE");  break;
    case 3: pixel.setPixelColor(0, pixel.Color(255, 255, 255)); Serial.println("LED: WHITE"); break;
    case 4: pixel.setPixelColor(0, 0); Serial.println("LED: OFF"); break;
  }
  pixel.show();
  stage = (stage + 1) % 5;

  Serial.printf("Heartbeat #%lu | uptime %lus | free heap %u\n",
                count++, millis() / 1000, ESP.getFreeHeap());

  delay(700);
}