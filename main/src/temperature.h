#ifndef TEMPERATURE_H
#define TEMPERATURE_H

#include <Arduino.h>

class Temperature {
	public:
        Temperature();
        void Setup();
        float GetTemperatureCelsius();
        float GetHumidityPercent();
	private:

};

#endif
