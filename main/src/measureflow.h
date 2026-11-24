#ifndef MEASUREFLOW_H
#define MEASUREFLOW_H

#include <Arduino.h>
#include "screen.h"
#include "keyboard.h"
#include "mq3.h"
#include "temperature.h"
#include "datahandler.h"
#include "led.h"
#include "buzzer.h"
#include "network.h"

// Keep in sync with READING_USERNAME_MAX_LEN in datahandler.h (that one
// includes the null terminator, this one is just the letter budget).
#define MEASURE_USERNAME_MAX_LEN 10

class MeasureFlow {
	public:
		MeasureFlow();

		void Setup(Screen* screenIn, Keyboard* keyboardIn, MQ3* mq3In, Temperature* temperatureIn,
		           DataHandler* dataHandlerIn, Led* ledIn, Buzzer* buzzerIn, Network* networkIn);

		// Call every loop (when maintenance mode is not active).
		void Update();

	private:
		enum class State {
			kIdle,
			kEnteringUsername,
			// Covers both "still warming up" and "warmed up, waiting for a
			// '#' press" - they share the same screen layout (name/blank/
			// status/live ppm), differing only in what the status row says
			// and whether '#' does anything yet. See HandleReadyToStart().
			kReadyToStart,
		};

		void HandleIdle(char key, bool confirmed);
		void HandleUsernameEntry(char key, bool confirmed);
		void HandleReadyToStart(char key, bool confirmed);

		// Blocking: runs the fixed 3-2-1 countdown, 5s sample collection
		// (with beeps/LED feedback), and result display in one go. Nothing
		// else needs to happen concurrently with this ritual.
		void RunMeasurementSequence();

		void DrawUsernamePrompt(char previewChar, bool confirmed);

		// Connects (briefly, with a bounded timeout), hands off to the as-yet
		// unbuilt upload step, then disconnects either way. No-op if there's
		// nothing pending or no saved network - no point powering the radio
		// up for nothing.
		void SyncPendingData();

		Screen* screen;
		Keyboard* keyboard;
		MQ3* mq3;
		Temperature* temperature;
		DataHandler* dataHandler;
		Led* led;
		Buzzer* buzzer;
		Network* network;

		State state;
		char username[MEASURE_USERNAME_MAX_LEN + 1];
		uint8_t usernameLength;

		// Tracks consecutive '#' taps for the "3 taps confirms" gesture.
		int hashTapCount;
		unsigned long lastHashTapMillis;
};

#endif
