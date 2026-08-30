#ifndef WEATHERSTATION_H
#define WEATHERSTATION_H

#include "SolarDevice.h"
#include <fstream>

class WeatherStation : public SolarDevice {
private:
    double irradiance;
    double temperature;
    double windSpeed;

public:
    WeatherStation(const std::string& id, const std::string& f, const std::string& loc, 
                   const std::string& date, int st,
                   double irr, double temp, double wind);
    
    double calculateEfficiency() const override;
    bool detectFault() const override;
    void displayInfo() const override;
    void saveToCSV(std::ofstream& file) const override;
    std::string getDeviceType() const override { return "WeatherStation"; }

    double getIrradiance() const { return irradiance; }
    double getTemperature() const { return temperature; }
    double getWindSpeed() const { return windSpeed; }

    void setIrradiance(double i) { irradiance = i; }
    void setTemperature(double t) { temperature = t; }
    void setWindSpeed(double w) { windSpeed = w; }
};

#endif