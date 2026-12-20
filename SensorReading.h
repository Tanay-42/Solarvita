#ifndef SENSORREADING_H
#define SENSORREADING_H

#include <string>

class SensorReading {
private:
    std::string deviceId;
    std::string parameterName;
    double value = 0.0;
    std::string timestamp;

public:
    SensorReading(const std::string& id, const std::string& param, double val, const std::string& ts);
    SensorReading() = default;

    std::string getDeviceId() const { return deviceId; }
    std::string getParameterName() const { return parameterName; }
    double getValue() const { return value; }
    std::string getTimestamp() const { return timestamp; }

    void setDeviceId(const std::string& id) { deviceId = id; }
    void setParameterName(const std::string& param) { parameterName = param; }
    void setValue(double val) { value = val; }
    void setTimestamp(const std::string& ts) { timestamp = ts; }
};

#endif