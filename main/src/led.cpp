#include "led.h"
#include <Adafruit_NeoPixel.h>

namespace {

// Onboard addressable RGB LED - this is the common pin on ESP32-S3-DevKitC-1
// boards, but double-check against your board's schematic/silkscreen if it
// doesn't light up (some revisions use GPIO38 instead).
const int kLedPin = 48;
const int kLedCount = 1;

Adafruit_NeoPixel pixel(kLedCount, kLedPin, NEO_GRB + NEO_KHZ800);

} // namespace

Led::Led() : mode(Mode::kOff), color{0, 0, 0}, intervalMs(0), lastToggleMillis(0), blinkOn(false) {
}

void Led::Setup() {
    pixel.begin();
    pixel.setBrightness(40); // keep it comfortable to look at directly
    Off();
}

void Led::ApplyColor(LedColor c) {
    pixel.setPixelColor(0, pixel.Color(c.r, c.g, c.b));
    pixel.show();
}

void Led::SetSolid(LedColor c) {
    mode = Mode::kSolid;
    color = c;
    ApplyColor(color);
}

void Led::SetBlinking(LedColor c, unsigned long interval) {
    mode = Mode::kBlinking;
    color = c;
    intervalMs = interval;
    blinkOn = true;
    lastToggleMillis = millis();
    ApplyColor(color);
}

void Led::Off() {
    mode = Mode::kOff;
    ApplyColor(LedColor{0, 0, 0});
}

void Led::Update() {
    if (mode != Mode::kBlinking) return;
    if (millis() - lastToggleMillis < intervalMs) return;

    lastToggleMillis = millis();
    blinkOn = !blinkOn;
    ApplyColor(blinkOn ? color : LedColor{0, 0, 0});
}
