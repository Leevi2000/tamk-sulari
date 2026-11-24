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
		// blinking - toggles the pixel on/off on a non-blocking timer.
		// No-op in solid/off mode.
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
		unsigned long intervalMs;
		unsigned long lastToggleMillis;
		bool blinkOn;
};

#endif
