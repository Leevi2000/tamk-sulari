#include <Keypad.h> // Let's include the Keypad library for the sake of simplicity as of now.
// We can later refactor this to use our own implementation of the keypad if needed.

#include <string.h>

#include "keyboard.h"

namespace {

const unsigned long MULTITAP_TIMEOUT_MS = 500;

// Characters each key cycles through, in press order, digit last -
// matches old phone keypads (e.g. pressing 2 repeatedly: A, B, C, 2).
struct KeyCycle {
    char key;
    const char* chars;
};

const KeyCycle kKeyCycles[] = {
    {'1', "1"},
    {'2', "ABC2"},
    {'3', "DEF3"},
    {'4', "GHI4"},
    {'5', "JKL5"},
    {'6', "MNO6"},
    {'7', "PQRS7"},
    {'8', "TUV8"},
    {'9', "WXYZ9"},
    {'0', " 0"},
};

const char* CycleForKey(char key) {
    for (const KeyCycle& cycle : kKeyCycles) {
        if (cycle.key == key) return cycle.chars;
    }
    return nullptr; // '*' and '#' aren't cycling keys
}

char activeKey = NO_KEY;       // key currently being cycled through, NO_KEY if none
int pressCount = 0;            // how many times activeKey has been pressed in a row
char workingChar = '\0';       // character the cycle is currently sitting on (not yet committed)

bool hasConfirmedChar = false; // true once a character is ready to be read via GetCharacter()
char confirmedChar = '\0';

unsigned long lastPressMillis = 0;

// Locks in workingChar as output and stops the current cycle.
void CommitWorkingChar() {
    if (activeKey == NO_KEY) return;
    confirmedChar = workingChar;
    hasConfirmedChar = true;
    activeKey = NO_KEY;
}

} // namespace

const byte ROWS = 4;
const byte COLS = 3;

// Keypad layout
char keys[ROWS][COLS] = {
  {'1', '2', '3'},
  {'4', '5', '6'},
  {'7', '8', '9'},
  {'*', '0', '#'}
};

// Row pins: row1, row2, row3, row4
byte rowPins[ROWS] = {7, 15, 16, 17};

// Column pins: col1, col2, col3
byte colPins[COLS] = {4, 5, 6};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

Keyboard::Keyboard() {}

void Keyboard::Setup() {
    Serial.println();
    Serial.println("3x4 keypad ready.");
    lastPressMillis = millis();
}

void Keyboard::Update() {
    char key = keypad.getKey();
    unsigned long now = millis();

    if (key != NO_KEY) {
        Serial.print("Key pressed: ");
        Serial.println(key);

        bool isSameKey = (key == activeKey) && (now - lastPressMillis <= MULTITAP_TIMEOUT_MS);
        const char* cycle = CycleForKey(key);

        if (!isSameKey) {
            CommitWorkingChar(); // flush whatever was being cycled before switching keys
            activeKey = key;
            pressCount = 0;

            if (cycle != nullptr) {
                workingChar = cycle[pressCount % strlen(cycle)];
            } else {
                // '*' / '#': commit immediately, exactly once for this
                // discrete press. activeKey is deliberately left set to
                // `key` here (CommitWorkingChar() would normally clear it)
                // so further scans while the same key stays physically
                // held are recognised as "still the same press" below -
                // without that, every scan looked like a brand new press
                // for as long as the key stayed down, flooding repeated
                // confirms and making hold-to-confirm unusable.
                workingChar = key;
                confirmedChar = key;
                hasConfirmedChar = true;
            }
        } else if (cycle != nullptr) {
            pressCount++;
            workingChar = cycle[pressCount % strlen(cycle)];
        }
        // else: '*'/'#' still held from the same press - already
        // committed above, nothing more to do until it's released.

        lastPressMillis = now;
    } else if (activeKey != NO_KEY) {
        if (CycleForKey(activeKey) == nullptr) {
            // Non-cycling key ('*'/'#') was just released - re-arm right
            // away so the next tap counts as a new press, rather than
            // waiting out the multitap timeout below (which would
            // otherwise swallow a quick second tap as "still the same
            // press").
            activeKey = NO_KEY;
        } else if (now - lastPressMillis > MULTITAP_TIMEOUT_MS) {
            // No new press for long enough after the last one: lock in the character.
            CommitWorkingChar();
        }
    }
}

char Keyboard::GetCharacter(bool &confirmed) {
    confirmed = hasConfirmedChar;
    if (hasConfirmedChar) {
        hasConfirmedChar = false;
        return confirmedChar;
    }
    return workingChar; // in-progress preview, e.g. for showing on a display mid-cycle
}

bool Keyboard::HasPendingPreview() {
    return (activeKey != NO_KEY) && (CycleForKey(activeKey) != nullptr);
}
