#include "mq3.h"
#include <math.h>
#include <Preferences.h>

namespace {

const char* kCalibrationNamespace = "mq3cal";
const char* kRoKey = "ro";

Preferences prefs;

const int kAnalogPin = 2; // ESP32-S3 ADC pin wired to the MQ3 analog output

const float kAdcMaxValue = 4095.0f; // 12-bit ADC resolution on ESP32-S3

const int kSampleCount = 15;
const int kSampleIntervalMs = 50;

// Calibration needs a much longer, steadier average than a quick snapshot -
// the original ~750ms window (kSampleCount * kSampleIntervalMs, still used
// for on-demand readings below) left far too much margin for error in the
// one baseline (Ro) every later reading gets scaled against. Tune between
// ~60000-120000 as needed.
const unsigned long kCalibrationDurationMs = 90000;
const unsigned long kCalibrationSampleIntervalMs = 500;
const int kCalibrationSampleCount = kCalibrationDurationMs / kCalibrationSampleIntervalMs; // 180

// Rs/Ro of the sensor sitting in ordinary clean air, where Ro is the
// resistance the datasheet itself calibrates against (0.4mg/L, ~200ppm of
// alcohol - not zero alcohol). Reproducing that exact calibration gas by
// hand isn't practical, so - like most MQ-3 projects - we approximate it
// with this commonly used clean-air ratio and calibrate Ro from ordinary
// room air instead.
const float kCleanAirRatio = 60.0f;

// mg/L = kRegressionA * (Rs/Ro)^kRegressionB, fitted to the "Alcohol" curve
// in Fig.3 of the MQ-3 datasheet - that curve's x-axis is mg/L, not ppm
// (at ratio=1, i.e. Rs/Ro's defining point, this gives ~0.39, matching the
// datasheet's own ~0.4mg/L calibration concentration). These are the
// standard coefficients used across MQ-3 projects for that curve.
const float kRegressionA = 0.3934f;
const float kRegressionB = -1.4075f;

// Ethanol: 1ppm = 1.88mg/m3, so 1mg/L (= 1000mg/m3) = ~530.7ppm.
const float kMgPerLToPpm = 530.7f;

// Standard blood:breath alcohol partition ratio (approximate - varies
// person to person; this is the textbook value consumer breathalyzers use).
// mg/L of breath * (kBloodBreathRatio/1000) gives an approximate BAC in
// permille (g alcohol per kg blood, roughly g/L).
const float kBloodBreathRatio = 2100.0f;

// Rs/Ro vs temperature at 33%RH, digitized from Fig.4 of the MQ-3 datasheet,
// normalized so the ratio is 1.0 at the sensor's 20C reference temperature.
const float kTempTableC[] = {-10, 0, 10, 20, 30, 40, 50};
const float kTempTableRatio[] = {1.60f, 1.40f, 1.20f, 1.00f, 0.92f, 0.88f, 0.84f};
const int kTempTableSize = sizeof(kTempTableC) / sizeof(kTempTableC[0]);

float ro = 0.0f;
bool calibrated = false;

const unsigned long kWarmupMs = 45000;
unsigned long warmupStartMillis = 0;

// How much the sensor's resistance drifts at a given temperature relative
// to the 20C datasheet reference, via linear interpolation over the
// digitized curve above. Clamped to the table's ends outside its range.
float TemperatureCorrectionFactor(float temperatureC) {
    if (temperatureC <= kTempTableC[0]) return kTempTableRatio[0];
    if (temperatureC >= kTempTableC[kTempTableSize - 1]) return kTempTableRatio[kTempTableSize - 1];

    for (int i = 0; i < kTempTableSize - 1; i++) {
        if (temperatureC <= kTempTableC[i + 1]) {
            float span = kTempTableC[i + 1] - kTempTableC[i];
            float t = (temperatureC - kTempTableC[i]) / span;
            return kTempTableRatio[i] + t * (kTempTableRatio[i + 1] - kTempTableRatio[i]);
        }
    }
    return 1.0f; // unreachable
}

// Single raw reading, proportional to the sensor's resistance (Rs). The
// load resistor's actual value cancels out once this is turned into a
// Rs/Ro ratio, as long as it stays the same between calibration and
// measurement - which it does, it's the same physical resistor.
float ReadRawResistanceRatio() {
    int adc = analogRead(kAnalogPin);
    if (adc < 1) adc = 1; // avoid divide-by-zero on a disconnected/shorted pin
    return (kAdcMaxValue / adc) - 1.0f;
}

// Drops samples more than one standard deviation from the mean, then
// averages what's left. Falls back to the plain mean if that removes
// everything.
float RemoveOutliers(float* samples, int count) {
    float sum = 0;
    for (int i = 0; i < count; i++) sum += samples[i];
    float mean = sum / count;

    float variance = 0;
    for (int i = 0; i < count; i++) variance += (samples[i] - mean) * (samples[i] - mean);
    float stddev = sqrt(variance / count);

    float filteredSum = 0;
    int filteredCount = 0;
    for (int i = 0; i < count; i++) {
        if (fabs(samples[i] - mean) <= stddev) {
            filteredSum += samples[i];
            filteredCount++;
        }
    }

    return filteredCount > 0 ? (filteredSum / filteredCount) : mean;
}

// Takes several readings and returns a single outlier-filtered average,
// normalized to what the sensor would read at the 20C reference temperature.
float CollectNormalizedReading(float temperatureC) {
    float samples[kSampleCount];
    for (int i = 0; i < kSampleCount; i++) {
        samples[i] = ReadRawResistanceRatio();
        delay(kSampleIntervalMs);
    }

    float rawReading = RemoveOutliers(samples, kSampleCount);
    return rawReading / TemperatureCorrectionFactor(temperatureC);
}

// Same idea as CollectNormalizedReading(), but averaged over the much
// longer kCalibrationDurationMs window - used only by Calibrate().
float CollectCalibrationReading(float temperatureC) {
    float samples[kCalibrationSampleCount];
    for (int i = 0; i < kCalibrationSampleCount; i++) {
        samples[i] = ReadRawResistanceRatio();
        delay(kCalibrationSampleIntervalMs);
    }

    float rawReading = RemoveOutliers(samples, kCalibrationSampleCount);
    return rawReading / TemperatureCorrectionFactor(temperatureC);
}

// Shared by StartMeasure() and SamplePpm() - ratio is normalizedReading/ro.
float RatioToPpm(float ratio) {
    float mgPerL = kRegressionA * pow(ratio, kRegressionB);
    return mgPerL * kMgPerLToPpm;
}

} // namespace

MQ3::MQ3() {
    // Constructor implementation
}

void MQ3::Setup() {
    pinMode(kAnalogPin, INPUT);
    warmupStartMillis = millis();

    // Pick up a calibration from a previous power cycle, if there is one,
    // so the sensor doesn't need re-warming/re-calibrating on every boot.
    prefs.begin(kCalibrationNamespace, true);
    float storedRo = prefs.getFloat(kRoKey, 0.0f);
    prefs.end();

    if (storedRo > 0.0f) {
        ro = storedRo;
        calibrated = true;
    }
}

bool MQ3::Calibrate(float temperatureC) {
    // Sensor should already be warmed up (see datasheet preheat time) and
    // sitting in ordinary clean air when this is called. Takes ~90s (see
    // kCalibrationDurationMs) - this blocks the caller for that whole time.
    float normalizedReading = CollectCalibrationReading(temperatureC);
    ro = normalizedReading / kCleanAirRatio;
    calibrated = (ro > 0.0f);

    if (calibrated) {
        prefs.begin(kCalibrationNamespace, false);
        prefs.putFloat(kRoKey, ro);
        prefs.end();
    }

    return calibrated;
}

int MQ3::GetRawAdc() {
    return analogRead(kAnalogPin);
}

bool MQ3::IsCalibrated() {
    return calibrated;
}

float MQ3::StartMeasure(bool &state, float temperatureC) {
    if (!calibrated) {
        state = false;
        return -1;
    }

    float normalizedReading = CollectNormalizedReading(temperatureC);
    state = true;
    return RatioToPpm(normalizedReading / ro);
}

float MQ3::SamplePpm(float temperatureC) {
    if (!calibrated) return -1;

    float normalizedReading = ReadRawResistanceRatio() / TemperatureCorrectionFactor(temperatureC);
    return RatioToPpm(normalizedReading / ro);
}

float MQ3::GetRatio(float temperatureC) {
    if (!calibrated) return -1;

    float normalizedReading = ReadRawResistanceRatio() / TemperatureCorrectionFactor(temperatureC);
    return normalizedReading / ro;
}

float MQ3::PpmToPermille(float ppm) {
    float mgPerLBreath = ppm / kMgPerLToPpm;
    return mgPerLBreath * (kBloodBreathRatio / 1000.0f);
}

bool MQ3::IsWarmedUp() {
    return (millis() - warmupStartMillis) >= kWarmupMs;
}

unsigned long MQ3::GetWarmupRemainingMs() {
    unsigned long elapsed = millis() - warmupStartMillis;
    return (elapsed >= kWarmupMs) ? 0 : (kWarmupMs - elapsed);
}
