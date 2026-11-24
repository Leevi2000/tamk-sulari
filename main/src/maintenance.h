#ifndef MAINTENANCE_H
#define MAINTENANCE_H

#include <Arduino.h>
#include "screen.h"
#include "keyboard.h"
#include "mq3.h"
#include "network.h"
#include "temperature.h"

class Maintenance {
	public:
		Maintenance();

		// Wires up the other modules maintenance mode needs to drive, and
		// the pin the mode switch is wired to (switch closed to GND = active).
		void Setup(Screen* screenIn, Keyboard* keyboardIn, MQ3* mq3In, Network* networkIn,
		           Temperature* temperatureIn, int switchPinIn);

		// Call every loop. Returns true while maintenance mode is active -
		// in that case it already owns the keypad and screen for this
		// iteration, so main.ino's normal flow should be skipped.
		bool Update();

	private:
		enum class Task {
			kNone,
			kCalibrateMq3,
			kNetworkConfig,
		};

		void DrawStatus();
		void HandleTaskSelection(char key, bool confirmed);
		void StartTask(Task task);
		void AbortCurrentTask();
		void ShowExitingMessage();

		Screen* screen;
		Keyboard* keyboard;
		MQ3* mq3;
		Network* network;
		Temperature* temperature;

		int switchPin;
		bool wasActive;

		Task currentTask;
		char repeatKey;
		int repeatCount;
		unsigned long lastRepeatPressMillis;
};

#endif
