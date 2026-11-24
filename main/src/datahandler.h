#ifndef DATAHANDLER_H
#define DATAHANDLER_H

#include <Arduino.h>

// Ring buffer capacity for readings waiting to be uploaded. Sized for a
// comfortable offline stretch, not for the max NVS could technically hold -
// at 8 bytes/entry this is ~400 bytes against the ~20KB NVS partition.
#define DATAHANDLER_MAX_PENDING 50
#define DATAHANDLER_LEADERBOARD_SIZE 10
#define READING_USERNAME_MAX_LEN 11 // 10 chars + null terminator

// One alcohol measurement. Used both for the pending (unsent) log and for
// leaderboard entries - a leaderboard slot is just a copy of a reading that
// was high enough to keep around.
struct Reading {
	uint32_t timestamp;
	float bacPpm;
	char username[READING_USERNAME_MAX_LEN];
};

class DataHandler {
	public:
		DataHandler();

		// Loads the pending-log and leaderboard state out of flash. Call
		// once from setup(), before WriteData()/GetLeaderboard() are used.
		void Setup();

		// Remembers Wi-Fi credentials for Network to connect with later.
		// Single slot - overwrites whatever was stored before. If this
		// device should remember more than one network, say so and this
		// can grow into a small list instead.
		void AddNetwork(const String& ssid, const String& password);
		String GetNetworkSsid();
		String GetNetworkPassword();
		bool HasNetwork();

		// Appends a reading to the pending ring buffer (persisted to flash
		// immediately, so it survives a power loss before upload) and
		// checks it against the local leaderboard. If the buffer is full,
		// the oldest unsent reading is dropped to make room. username is
		// truncated to READING_USERNAME_MAX_LEN-1 chars.
		void WriteData(const char* username, float bacPpm);

		// Readings still waiting to be uploaded, oldest first.
		uint16_t GetPendingCount();
		Reading GetPendingEntry(uint16_t index); // index: 0 .. GetPendingCount()-1
		void ClearPending(); // call once a batch has been uploaded successfully

		// 1st place = GetLeaderboard(1). Returns {0, -1} for a rank that
		// hasn't been filled yet (fewer than n readings taken so far).
		Reading GetLeaderboard(int n);

	private:
		void UpdateLeaderboard(const Reading& candidate);

		void LoadPendingFromFlash();
		void SavePendingToFlash();
		void LoadLeaderboardFromFlash();
		void SaveLeaderboardToFlash();

		Reading pending[DATAHANDLER_MAX_PENDING];
		uint16_t pendingHead;   // index of the oldest valid entry
		uint16_t pendingCount;  // number of valid entries currently stored

		Reading leaderboard[DATAHANDLER_LEADERBOARD_SIZE];
		uint8_t leaderboardCount; // filled ranks so far, grows up to DATAHANDLER_LEADERBOARD_SIZE
};

#endif
