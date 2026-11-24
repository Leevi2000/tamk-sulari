#ifndef BUZZER_H
#define BUZZER_H

#include <Arduino.h>

class Buzzer {
	public:
		Buzzer();
		void Setup();

		// Non-blocking: starts a tone that stops itself after durationMs
		// (uses the ESP32 core's own LEDC-timer-backed tone()).
		void Beep(unsigned int frequencyHz, unsigned long durationMs);

	private:
		int pin;
};

#endif
