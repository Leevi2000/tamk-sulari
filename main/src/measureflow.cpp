#include "measureflow.h"
#include "directuart.h"

namespace {

const unsigned long kCountdownSeconds = 3;
const unsigned long kMeasureDurationMs = 5000;
const unsigned long kSampleIntervalMs = 100;
const int kSampleCount = kMeasureDurationMs / kSampleIntervalMs; // 50

const unsigned int kBeepFrequencyHz = 1000;
const unsigned long kShortBeepMs = 120;
const unsigned long kLongBeepMs = 700;

const unsigned long kLedBlinkIntervalMs = 300;
const unsigned long kResultGreenHoldMs = 3000;
const unsigned long kResultDisplayMs = 8000;

const LedColor kLedOrange = {255, 80, 0};
const LedColor kLedGreen = {0, 255, 0};

const int kConfirmTapsRequired = 3;
const unsigned long kConfirmTapWindowMs = 2000; // max gap between taps that still counts as the same streak

const unsigned long kSyncConnectTimeoutMs = 8000;
const unsigned long kSyncStatusDisplayMs = 1500;

// A real exhale should spike well above ambient/noise - samples below this
// floor mean "no blow seen at all" (tunable once tested against the actual
// sensor/calibration).
const float kMinBreathPpm = 30.0f;
// Within the window, only count samples that got at least this close to the
// peak reading as "part of the blow" - excludes the ramp-up/tail where the
// user wasn't fully exhaling into the sensor yet.
const float kBreathThresholdFraction = 0.5f;

struct BreathAnalysis {
    float ppm;          // average of the samples that looked like a real exhale, else just the peak seen
    bool breathDetected;
};

// ppm is always populated (even when breathDetected is false) so a failed
// test still shows what the sensor actually saw, instead of just "no breath".
BreathAnalysis AnalyzeSamples(float* samples, int count) {
    float maxSample = samples[0];
    for (int i = 1; i < count; i++) {
        if (samples[i] > maxSample) maxSample = samples[i];
    }

    if (maxSample < kMinBreathPpm) return BreathAnalysis{maxSample, false};

    float threshold = maxSample * kBreathThresholdFraction;
    float sum = 0;
    int n = 0;
    for (int i = 0; i < count; i++) {
        if (samples[i] >= threshold) {
            sum += samples[i];
            n++;
        }
    }

    return (n > 0) ? BreathAnalysis{sum / n, true} : BreathAnalysis{maxSample, false};
}

} // namespace

MeasureFlow::MeasureFlow()
    : screen(nullptr), keyboard(nullptr), mq3(nullptr), temperature(nullptr), dataHandler(nullptr),
      led(nullptr), buzzer(nullptr), network(nullptr), state(State::kIdle), usernameLength(0),
      hashTapCount(0), lastHashTapMillis(0) {
    username[0] = '\0';
}

void MeasureFlow::Setup(Screen* screenIn, Keyboard* keyboardIn, MQ3* mq3In, Temperature* temperatureIn,
                         DataHandler* dataHandlerIn, Led* ledIn, Buzzer* buzzerIn, Network* networkIn) {
    screen = screenIn;
    keyboard = keyboardIn;
    mq3 = mq3In;
    temperature = temperatureIn;
    dataHandler = dataHandlerIn;
    led = ledIn;
    buzzer = buzzerIn;
    network = networkIn;
}

void MeasureFlow::Update() {
    bool confirmed = false;
    char key = keyboard->GetCharacter(confirmed);

    switch (state) {
        case State::kIdle:
            HandleIdle(key, confirmed);
            break;
        case State::kEnteringUsername:
            HandleUsernameEntry(key, confirmed);
            break;
        case State::kReadyToStart:
            HandleReadyToStart(key, confirmed);
            break;
    }
}

void MeasureFlow::HandleIdle(char key, bool confirmed) {
    float temperatureC = temperature->GetTemperatureCelsius();
    float ambientPpm = mq3->SamplePpm(temperatureC);

    screen->SetTextSize(2);
    screen->Println("ALCOMETER");
    screen->Println("# to start");

    screen->SetTextSize(1);
    screen->Println(String("temp: ") + String(temperatureC, 1) +
                     " ppm: " + String(ambientPpm, 1));
    screen->Println(String("adc: ") + mq3->GetRawAdc()); // TEMP debug - remove later
    screen->Println(String("ratio: ") + String(mq3->GetRatio(temperatureC), 3)); // TEMP debug - remove later
    screen->UpdateDisplay();

    if (confirmed && key == '#') {
        username[0] = '\0';
        usernameLength = 0;
        hashTapCount = 0;
        state = State::kEnteringUsername;
    }
}

void MeasureFlow::HandleUsernameEntry(char key, bool confirmed) {
    if (confirmed) {
        if (key == '#') {
            unsigned long now = millis();
            bool withinWindow = (now - lastHashTapMillis <= kConfirmTapWindowMs);
            hashTapCount = withinWindow ? (hashTapCount + 1) : 1;
            lastHashTapMillis = now;

            // Require at least one character so three stray taps before
            // typing anything can't confirm an empty name.
            if (usernameLength > 0 && hashTapCount >= kConfirmTapsRequired) {
                hashTapCount = 0;
                state = State::kReadyToStart;
                return;
            }
        } else {
            hashTapCount = 0; // any other key breaks the '#' tap streak

            if (key == '*') {
                if (usernameLength > 0) {
                    usernameLength--;
                    username[usernameLength] = '\0';
                }
            } else if (usernameLength < MEASURE_USERNAME_MAX_LEN) {
                username[usernameLength++] = key;
                username[usernameLength] = '\0';
            }
        }
    }

    DrawUsernamePrompt(key, confirmed);
}

void MeasureFlow::DrawUsernamePrompt(char previewChar, bool confirmed) {
    // Fixed-width slot display: typed characters replace their dash, an
    // in-progress multi-tap preview (e.g. "A" after one press of '2') shows
    // live in the next empty slot so it's not a blind guess how many more
    // taps are needed to reach the desired letter.
    char slots[MEASURE_USERNAME_MAX_LEN + 1];
    for (uint8_t i = 0; i < MEASURE_USERNAME_MAX_LEN; i++) {
        slots[i] = (i < usernameLength) ? username[i] : '-';
    }
    slots[MEASURE_USERNAME_MAX_LEN] = '\0';

    if (!confirmed && keyboard->HasPendingPreview() && usernameLength < MEASURE_USERNAME_MAX_LEN) {
        slots[usernameLength] = previewChar;
    }

    screen->SetTextSize(2);
    screen->PrintlnCentered("NAME:");
    screen->Println(slots);

    screen->SetTextSize(1);
    screen->Println("*=del ###=ok");
    screen->UpdateDisplay();
}

void MeasureFlow::HandleReadyToStart(char key, bool confirmed) {
    if (!mq3->IsCalibrated()) {
        // Re-checked every call, so this clears itself as soon as a
        // maintenance-mode calibration (5x '*') succeeds.
        screen->SetTextSize(2);
        screen->Println(username);
        screen->Println("");
        screen->Println("NOT CAL.");
        screen->SetTextSize(1);
        screen->Println("Use maint. mode");
        screen->UpdateDisplay();
        return;
    }

    bool warmedUp = mq3->IsWarmedUp();
    float temperatureC = temperature->GetTemperatureCelsius();
    float currentPpm = mq3->SamplePpm(temperatureC);

    screen->SetTextSize(2);
    screen->Println(username);
    if (warmedUp) {
        screen->Println("# to begin");
    } else {
        unsigned long remainingSec = (mq3->GetWarmupRemainingMs() + 999) / 1000;
        screen->Println(String("READY: ") + remainingSec + "s");
    }

    screen->SetTextSize(1);
    screen->Println(""); // 1 blank size-1 row pushes the ppm/adc/ratio readout
    screen->Println(String("Now: ") + String(currentPpm, 1) + " ppm");
    screen->Println(String("ADC: ") + mq3->GetRawAdc()); // TEMP debug - remove later
    screen->Println(String("Ratio: ") + String(mq3->GetRatio(temperatureC), 3)); // TEMP debug - remove later
    screen->UpdateDisplay();

    if (warmedUp && confirmed && key == '#') {
        RunMeasurementSequence();
        state = State::kIdle;
    }
}

void MeasureFlow::RunMeasurementSequence() {
    screen->SetTextSize(2);
    uint8_t charsPerRow = screen->CharsPerRow();

    // --- 3-2-1 countdown, one short beep per second ---
    for (unsigned long secondsLeft = kCountdownSeconds; secondsLeft >= 1; secondsLeft--) {
        screen->PrintlnWrapped(username, charsPerRow);
        screen->Println("Get ready");
        screen->Println(String(secondsLeft) + "...");
        screen->UpdateDisplay();

        buzzer->Beep(kBeepFrequencyHz, kShortBeepMs);
        delay(1000);
    }

    // --- Collect samples while the user blows, with feedback ---
    buzzer->Beep(kBeepFrequencyHz, kLongBeepMs);
    led->SetBlinking(kLedOrange, kLedBlinkIntervalMs);

    screen->PrintlnWrapped(username, charsPerRow);
    screen->Println("Measuring");
    screen->Println("Blow now");
    screen->UpdateDisplay();

    // Read once and reuse - temperature doesn't meaningfully change over a
    // few seconds, and DFRobot_DHT20::getTemperature() is not a cheap
    // register read: it triggers a fresh sensor conversion and blocks on it
    // (~20-80ms+) every single call, which was silently stretching this
    // "5 second" loop out to 7+ seconds when called once per sample.
    float temperatureC = temperature->GetTemperatureCelsius();

    float samples[kSampleCount];
    for (int i = 0; i < kSampleCount; i++) {
        samples[i] = mq3->SamplePpm(temperatureC);
        led->Update();
        delay(kSampleIntervalMs);
    }

    led->SetSolid(kLedGreen);
    BreathAnalysis analysis = AnalyzeSamples(samples, kSampleCount);

    if (analysis.breathDetected) {
        dataHandler->WriteData(username, analysis.ppm);
    }

    delay(kResultGreenHoldMs);
    led->Off();

    // --- Show result - ppm and permille either way, even when the blow
    // check failed, so a failed test still shows what the sensor saw. ---
    float permille = mq3->PpmToPermille(analysis.ppm);

    screen->PrintlnWrapped(username, charsPerRow);
    if (!analysis.breathDetected) {
        screen->Println("No breath");
        screen->Println("detected");
    }
    screen->PrintlnWrapped(String(analysis.ppm, 1) + " ppm", charsPerRow);
    screen->PrintlnWrapped(String(permille, 2) + " permille", charsPerRow);
    screen->UpdateDisplay();

    // CSV line for manual logging during test sessions (e.g. tracking a
    // BAC curve over time) - paste straight into a spreadsheet. Header:
    // millis_ms,username,breath_detected,ppm,permille
    Serial.print("RESULT,");
    Serial.print(millis());
    Serial.print(",");
    Serial.print(username);
    Serial.print(",");
    Serial.print(analysis.breathDetected ? 1 : 0);
    Serial.print(",");
    Serial.print(analysis.ppm, 2);
    Serial.print(",");
    Serial.println(permille, 3);

    // --- SISÄINEN LOHKO: UART0 - rekisteriohjaus (see directuart.cpp) ---
    // Same physical UART0 as the Serial.print() calls above, but this
    // line is written by poking its TX FIFO register directly instead
    // of going through the Serial driver.
    DirectUart0WriteString("REGDIRECT: result line sent via raw UART0 FIFO\n");

    delay(kResultDisplayMs);

    SyncPendingData();
}

void MeasureFlow::SyncPendingData() {
    if (!dataHandler->HasNetwork() || dataHandler->GetPendingCount() == 0) return;

    screen->SetTextSize(1); // kept small - this is a background/status step, not a main screen
    uint8_t charsPerRow = screen->CharsPerRow();
    screen->PrintlnWrapped(username, charsPerRow);
    screen->Println("Syncing...");
    screen->UpdateDisplay();

    bool connected = network->ConnectStation(kSyncConnectTimeoutMs);

    if (connected) {
        // TODO: no upload protocol/server exists yet - once there is one,
        // walk DataHandler::GetPendingEntry(0..GetPendingCount()-1) here,
        // send them, and only call DataHandler::ClearPending() on confirmed
        // success. Deliberately NOT clearing pending data in the meantime,
        // so nothing is lost by pretending this succeeded.
        screen->PrintlnWrapped(username, charsPerRow);
        screen->Println("Connected");
        screen->Println("(upload not");
        screen->Println("wired up yet)");
    } else {
        screen->PrintlnWrapped(username, charsPerRow);
        screen->Println("Sync failed");
        screen->Println("(no connection)");
    }
    screen->UpdateDisplay();
    delay(kSyncStatusDisplayMs);

    network->DisconnectStation();
}
