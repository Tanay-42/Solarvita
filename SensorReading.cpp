#include "SensorReading.h"

SensorReading::SensorReading(const std::string& id, const std::string& param, double val, const std::string& ts)
    : deviceId(id), parameterName(param), value(val), timestamp(ts) {}