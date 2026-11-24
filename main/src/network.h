#ifndef NETWORK_H
#define NETWORK_H

#include <Arduino.h>
#include "datahandler.h"

class Network {
	public:
		Network();

		// dataHandlerIn supplies previously saved Wi-Fi credentials and is
		// where credentials entered through the config-mode web form get
		// stored. Does NOT connect - the radio stays off until something
		// actually needs it (see ConnectStation()/StartConfigMode()), since
		// Wi-Fi is one of the biggest current draws on a battery build.
		void Setup(DataHandler* dataHandlerIn);

		bool IsConnected();

		// Connects using saved credentials, blocking until connected or
		// timeoutMs elapses. Returns false (radio left on, for the caller to
		// power down via DisconnectStation()) if there are no saved
		// credentials or the attempt times out.
		bool ConnectStation(unsigned long timeoutMs);

		// Turns the radio off. Call once done with a connection (after a
		// ConnectStation() sync attempt, or instead of/after config mode).
		void DisconnectStation();

		// --- Network configuration mode ---
		// Starts a local Wi-Fi AP + web server so a phone can connect and
		// save new Wi-Fi credentials for the device to use.
		void StartConfigMode();
		void UpdateConfigMode(); // call every loop while config mode is active
		void StopConfigMode();
		bool IsConfigModeActive();

		// Short (<=10 char) phase text for the maintenance display to show
		// progress during configuration.
		String GetConfigPhaseText();

	private:
		DataHandler* dataHandler;
		bool configModeActive;
};

#endif
