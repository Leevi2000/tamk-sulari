#include "buzzer.h"

namespace {
const int kBuzzerPin = 12; // matches src/buzzermusic's BUZZER_PIN
} // namespace

Buzzer::Buzzer() : pin(kBuzzerPin) {
}

void Buzzer::Setup() {
    pinMode(pin, OUTPUT);
}

void Buzzer::Beep(unsigned int frequencyHz, unsigned long durationMs) {
    tone(pin, frequencyHz, durationMs);
}
