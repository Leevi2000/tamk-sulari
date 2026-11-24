#ifndef MQ3_H
#define MQ3_H

#include <Arduino.h>

class MQ3 {
	public:
        MQ3();

        // Also restores a calibration saved by a previous Calibrate() call
        // (across power cycles), if one exists.
        void Setup();

        // Call once with the sensor warmed up and sitting in ordinary air.
        // Returns false if the reading looked invalid. Persists on success,
        // so this doesn't need to be repeated on every boot.
        bool Calibrate(float temperatureC);

        // Takes a fresh reading and converts it to alcohol ppm using the
        // calibration curve. state is set to false (return value -1) if
        // Calibrate() hasn't succeeded yet.
        float StartMeasure(bool &state, float temperatureC);

        // Single fast reading (no averaging), suitable for repeated calling
        // across a multi-second measurement window. -1 if not calibrated.
        float SamplePpm(float temperatureC);

        // Rough BAC-equivalent in permille for a given breath ppm reading,
        // via the ~2100:1 blood:breath partition ratio textbook/consumer
        // breathalyzers use. This is an approximation on top of an
        // uncalibrated hobby gas sensor - treat it as indicative only, never
        // as a real basis for deciding whether it's safe to drive.
        float PpmToPermille(float ppm);

        // The datasheet wants the sensor powered for a while before trusting
        // it - tracked from Setup(). Not persisted: every power-up needs a
        // fresh warm-up regardless of a previously saved calibration.
        bool IsWarmedUp();
        unsigned long GetWarmupRemainingMs(); // 0 once warmed up

        // Debug: single raw ADC reading from the sensor pin, with none of
        // the averaging/outlier filtering used for real measurements -
        // use this to check the pin is actually seeing a live signal.
        int GetRawAdc();

        // Debug: the Rs/Ro ratio SamplePpm() would feed into the ppm curve,
        // returned directly instead of passing it through RatioToPpm() -
        // useful since that curve compresses small ratio changes into tiny
        // ppm numbers near the clean-air end. -1 if not calibrated.
        float GetRatio(float temperatureC);

        // True once a calibration is in effect, whether from this boot or
        // restored from flash.
        bool IsCalibrated();
	private:

};

#endif
