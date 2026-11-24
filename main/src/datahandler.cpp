#include "datahandler.h"
#include <Preferences.h>
#include <string.h>

namespace {

// Separate namespaces so clearing/rewriting one blob (e.g. ClearPending())
// never touches the other's keys.
const char* kNetworkNamespace = "network";
const char* kSsidKey = "ssid";
const char* kPasswordKey = "pass";

const char* kLogNamespace = "datalog";
const char* kPendingBlobKey = "pending";
const char* kPendingHeadKey = "pHead";
const char* kPendingCountKey = "pCount";
const char* kLeaderboardBlobKey = "board";
const char* kLeaderboardCountKey = "bCount";

Preferences prefs;

} // namespace

DataHandler::DataHandler() : pendingHead(0), pendingCount(0), leaderboardCount(0) {
}

void DataHandler::Setup() {
    LoadPendingFromFlash();
    LoadLeaderboardFromFlash();
}

void DataHandler::AddNetwork(const String& ssid, const String& password) {
    prefs.begin(kNetworkNamespace, false);
    prefs.putString(kSsidKey, ssid);
    prefs.putString(kPasswordKey, password);
    prefs.end();
}

String DataHandler::GetNetworkSsid() {
    prefs.begin(kNetworkNamespace, true);
    String ssid = prefs.getString(kSsidKey, "");
    prefs.end();
    return ssid;
}

String DataHandler::GetNetworkPassword() {
    prefs.begin(kNetworkNamespace, true);
    String password = prefs.getString(kPasswordKey, "");
    prefs.end();
    return password;
}

bool DataHandler::HasNetwork() {
    return GetNetworkSsid().length() > 0;
}

void DataHandler::WriteData(const char* username, float bacPpm) {
    Reading entry;
    entry.timestamp = millis() / 1000; // no RTC yet; swap for real time once NTP/network is wired up
    entry.bacPpm = bacPpm;
    strncpy(entry.username, username, READING_USERNAME_MAX_LEN - 1);
    entry.username[READING_USERNAME_MAX_LEN - 1] = '\0';

    if (pendingCount < DATAHANDLER_MAX_PENDING) {
        uint16_t writeIndex = (pendingHead + pendingCount) % DATAHANDLER_MAX_PENDING;
        pending[writeIndex] = entry;
        pendingCount++;
    } else {
        // Buffer's full - drop the oldest unsent reading rather than
        // refusing to log the newest one.
        pending[pendingHead] = entry;
        pendingHead = (pendingHead + 1) % DATAHANDLER_MAX_PENDING;
    }
    SavePendingToFlash();

    UpdateLeaderboard(entry);
}

uint16_t DataHandler::GetPendingCount() {
    return pendingCount;
}

Reading DataHandler::GetPendingEntry(uint16_t index) {
    if (index >= pendingCount) return Reading{0, -1, ""};
    uint16_t realIndex = (pendingHead + index) % DATAHANDLER_MAX_PENDING;
    return pending[realIndex];
}

void DataHandler::ClearPending() {
    pendingHead = 0;
    pendingCount = 0;
    SavePendingToFlash();
}

Reading DataHandler::GetLeaderboard(int n) {
    if (n < 1 || n > leaderboardCount) return Reading{0, -1, ""};
    return leaderboard[n - 1];
}

void DataHandler::UpdateLeaderboard(const Reading& candidate) {
    bool changed = false;

    if (leaderboardCount < DATAHANDLER_LEADERBOARD_SIZE) {
        leaderboard[leaderboardCount] = candidate;
        leaderboardCount++;
        changed = true;
    } else if (candidate.bacPpm > leaderboard[leaderboardCount - 1].bacPpm) {
        leaderboard[leaderboardCount - 1] = candidate;
        changed = true;
    }

    if (!changed) return;

    // At most 10 entries - a plain insertion sort is simpler than pulling
    // in qsort/std::sort for an array this small.
    for (int i = 1; i < leaderboardCount; i++) {
        Reading key = leaderboard[i];
        int j = i - 1;
        while (j >= 0 && leaderboard[j].bacPpm < key.bacPpm) {
            leaderboard[j + 1] = leaderboard[j];
            j--;
        }
        leaderboard[j + 1] = key;
    }

    SaveLeaderboardToFlash();
}

void DataHandler::LoadPendingFromFlash() {
    prefs.begin(kLogNamespace, true);
    pendingHead = prefs.getUShort(kPendingHeadKey, 0);
    pendingCount = prefs.getUShort(kPendingCountKey, 0);
    size_t got = prefs.getBytes(kPendingBlobKey, pending, sizeof(pending));
    prefs.end();

    if (got != sizeof(pending)) {
        // First boot, or DATAHANDLER_MAX_PENDING changed since the last
        // save - start from an empty buffer instead of trusting a
        // partial/mismatched read.
        pendingHead = 0;
        pendingCount = 0;
    }
}

void DataHandler::SavePendingToFlash() {
    prefs.begin(kLogNamespace, false);
    prefs.putBytes(kPendingBlobKey, pending, sizeof(pending));
    prefs.putUShort(kPendingHeadKey, pendingHead);
    prefs.putUShort(kPendingCountKey, pendingCount);
    prefs.end();
}

void DataHandler::LoadLeaderboardFromFlash() {
    prefs.begin(kLogNamespace, true);
    leaderboardCount = prefs.getUChar(kLeaderboardCountKey, 0);
    size_t got = prefs.getBytes(kLeaderboardBlobKey, leaderboard, sizeof(leaderboard));
    prefs.end();

    if (got != sizeof(leaderboard)) {
        leaderboardCount = 0;
    }
}

void DataHandler::SaveLeaderboardToFlash() {
    prefs.begin(kLogNamespace, false);
    prefs.putBytes(kLeaderboardBlobKey, leaderboard, sizeof(leaderboard));
    prefs.putUChar(kLeaderboardCountKey, leaderboardCount);
    prefs.end();
}
