#include "temperature.h"
#include <DFRobot_DHT20.h>

namespace {

// Temperature reading from sensor is about 2 degrees over what is should be.
// Take that into consideration when returning data.
const float kTemperatureOffsetC = -3.7f;

DFRobot_DHT20 dht20;

} // namespace

Temperature::Temperature(){
    // Constructor implementation
}

void Temperature::Setup() {
    dht20.begin();
}

float Temperature::GetTemperatureCelsius() {
    return dht20.getTemperature() + kTemperatureOffsetC;
}

float Temperature::GetHumidityPercent() {
    return dht20.getHumidity() * 100.0f;
}
