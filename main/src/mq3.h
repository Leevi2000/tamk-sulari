#ifndef MQ3_H
#define MQ3_H

#include <Arduino.h>

class MQ3 {
	public:
        MQ3();
        void Setup();

        // Call once with the sensor warmed up and sitting in ordinary air.
        // Returns false if the reading looked invalid.
        bool Calibrate(float temperatureC);

        // Takes a fresh reading and converts it to alcohol ppm using the
        // calibration curve. state is set to false (return value -1) if
        // Calibrate() hasn't succeeded yet.
        float StartMeasure(bool &state, float temperatureC);

        // Debug: single raw ADC reading from the sensor pin, with none of
        // the averaging/outlier filtering used for real measurements -
        // use this to check the pin is actually seeing a live signal.
        int GetRawAdc();
	private:

};

#endif
