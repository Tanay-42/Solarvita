#ifndef INVERTER_H
#define INVERTER_H

#include "SolarDevice.h"
#include <fstream>

class Inverter : public SolarDevice {
private:
    double capacityKW;
    double tempThreshold;
    double currentTemp;
    double currentOutputKW;

public:
    Inverter(const std::string& id, const std::string& f, const std::string& loc, 
             const std::string& date, int st,
             double cap, double threshold, double temp, double output);
    
    double calculateEfficiency() const override;
    bool detectFault() const override;
    void displayInfo() const override;
    void saveToCSV(std::ofstream& file) const override;
    std::string getDeviceType() const override { return "Inverter"; }

    double getCapacityKW() const { return capacityKW; }
    double getTempThreshold() const { return tempThreshold; }
    double getCurrentTemp() const { return currentTemp; }
    double getCurrentOutputKW() const { return currentOutputKW; }

    void setCapacityKW(double c) { capacityKW = c; }
    void setTempThreshold(double t) { tempThreshold = t; }
    void setCurrentTemp(double t) { currentTemp = t; }
    void setCurrentOutputKW(double o) { currentOutputKW = o; }
};

#endif