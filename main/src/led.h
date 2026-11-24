#ifndef LED_H
#define LED_H

#include <Arduino.h>

struct LedColor {
	uint8_t r;
	uint8_t g;
	uint8_t b;
};

class Led {
	public:
		Led();
		void Setup();

		void SetSolid(LedColor color);
		void SetBlinking(LedColor color, unsigned long intervalMs);
		void Off();

		// Call every loop (or every iteration of a sampling loop) while
		// blinking - toggles the pixel on/off whenever the hardware blink
		// timer (see led.cpp) has fired since the last call. No-op in
		// solid/off mode.
		void Update();

	private:
		enum class Mode {
			kOff,
			kSolid,
			kBlinking,
		};

		void ApplyColor(LedColor c);

		Mode mode;
		LedColor color;
		bool blinkOn;
};

#endif
