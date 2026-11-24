#include "maintenance.h"

namespace {

const int kRepeatsRequired = 5;
const unsigned long kRepeatWindowMs = 2000; // max gap between presses that still counts as "repeated"
const unsigned long kExitMessageMs = 2000;
const unsigned long kCalibrationResultMs = 1500;

// =====================================================================
// KESKEYTYSPALVELU #1: GPIO-keskeytys (pin-change interrupt)
// =====================================================================
// The maintenance switch used to be polled with digitalRead() on every
// single loop() iteration. Instead, attachInterrupt() hooks a real GPIO
// interrupt on both edges of the pin; the ISR below reads the pin
// exactly once per edge and caches the result, so Update() just reads
// the cached flag instead of re-sampling the pin itself every loop.
int switchPinForIsr = -1;
volatile bool switchActiveFlag = false;

// --- INTERRUPT SERVICE: GPIO pin-change ISR ---
void IRAM_ATTR OnMaintenanceSwitchChange() {
    switchActiveFlag = (digitalRead(switchPinForIsr) == LOW); // switch closed to GND = active
}

} // namespace

Maintenance::Maintenance()
    : screen(nullptr), keyboard(nullptr), mq3(nullptr), network(nullptr), temperature(nullptr),
      switchPin(-1), wasActive(false), currentTask(Task::kNone), repeatKey('\0'), repeatCount(0),
      lastRepeatPressMillis(0) {
}

void Maintenance::Setup(Screen* screenIn, Keyboard* keyboardIn, MQ3* mq3In, Network* networkIn,
                         Temperature* temperatureIn, int switchPinIn) {
    screen = screenIn;
    keyboard = keyboardIn;
    mq3 = mq3In;
    network = networkIn;
    temperature = temperatureIn;
    switchPin = switchPinIn;

    pinMode(switchPin, INPUT_PULLUP); // switch to GND pulls this LOW when maintenance is active

    switchPinForIsr = switchPin;
    switchActiveFlag = (digitalRead(switchPin) == LOW); // prime the flag before the ISR takes over
    attachInterrupt(digitalPinToInterrupt(switchPin), OnMaintenanceSwitchChange, CHANGE);
}

bool Maintenance::Update() {
    bool active = switchActiveFlag; // set by the GPIO interrupt above, not polled here

    if (active && !wasActive) {
        currentTask = Task::kNone;
        repeatCount = 0;
        screen->SetTextSize(1);
    }
    if (!active && wasActive) {
        AbortCurrentTask();
        ShowExitingMessage();
        screen->SetTextSize(2); // back to the normal (non-maintenance) default
    }
    wasActive = active;

    if (!active) return false;

    if (currentTask == Task::kNetworkConfig) {
        network->UpdateConfigMode();
    }

    bool confirmed = false;
    char key = keyboard->GetCharacter(confirmed);
    if (currentTask == Task::kNone) {
        HandleTaskSelection(key, confirmed);
    }

    DrawStatus();
    return true;
}

void Maintenance::HandleTaskSelection(char key, bool confirmed) {
    if (!confirmed || (key != '*' && key != '#')) return;

    unsigned long now = millis();
    bool isSameKey = (key == repeatKey) && (now - lastRepeatPressMillis <= kRepeatWindowMs);
    repeatCount = isSameKey ? (repeatCount + 1) : 1;
    repeatKey = key;
    lastRepeatPressMillis = now;

    if (repeatCount >= kRepeatsRequired) {
        repeatCount = 0;
        StartTask(key == '*' ? Task::kCalibrateMq3 : Task::kNetworkConfig);
    }
}

void Maintenance::StartTask(Task task) {
    currentTask = task;

    if (task == Task::kCalibrateMq3) {
        uint8_t charsPerRow = screen->CharsPerRow();

        screen->PrintlnWrapped("MAINTENANCE", charsPerRow);
        screen->Println("CALIBRATING");
        screen->UpdateDisplay();

        bool ok = mq3->Calibrate(temperature->GetTemperatureCelsius());

        screen->PrintlnWrapped("MAINTENANCE", charsPerRow);
        screen->Println(ok ? "CAL OK" : "CAL FAIL");
        screen->UpdateDisplay();
        delay(kCalibrationResultMs);

        currentTask = Task::kNone; // one-shot: done as soon as it ran
    } else if (task == Task::kNetworkConfig) {
        network->StartConfigMode(); // long-running - driven from Update() until aborted
    }
}

void Maintenance::AbortCurrentTask() {
    if (currentTask == Task::kNetworkConfig) {
        network->StopConfigMode();
    }
    currentTask = Task::kNone;
    repeatCount = 0;
}

void Maintenance::ShowExitingMessage() {
    uint8_t charsPerRow = screen->CharsPerRow();

    screen->Println("EXITING");
    screen->PrintlnWrapped("MAINTENANCE", charsPerRow);
    screen->UpdateDisplay();
    delay(kExitMessageMs);
}

void Maintenance::DrawStatus() {
    uint8_t charsPerRow = screen->CharsPerRow();

    screen->PrintlnWrapped("MAINTENANCE", charsPerRow);
    screen->PrintlnWrapped(network->IsConnected() ? "CONNECTED" : "DISCONNECTED", charsPerRow);

    if (currentTask == Task::kNetworkConfig) {
        screen->PrintlnWrapped(network->GetConfigPhaseText(), charsPerRow);
    } else if (repeatCount > 0) {
        screen->Println(String(repeatKey) + " x" + repeatCount);
    } else {
        screen->Println("*CAL #CFG");
    }

    screen->UpdateDisplay();
}
