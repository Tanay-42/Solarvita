#ifndef GRIDTIEMETER_H
#define GRIDTIEMETER_H

#include "SolarDevice.h"
#include <fstream>

class GridTieMeter : public SolarDevice {
private:
    double capacity;
    double gridVoltage;
    double ratedVoltage;

public:
    GridTieMeter(const std::string& id, const std::string& f, const std::string& loc, 
                 const std::string& date, int st,
                 double cap, double gridV, double ratedV);
    
    double calculateEfficiency() const override;
    bool detectFault() const override;
    void displayInfo() const override;
    void saveToCSV(std::ofstream& file) const override;
    std::string getDeviceType() const override { return "GridTieMeter"; }

    double getCapacity() const { return capacity; }
    double getGridVoltage() const { return gridVoltage; }
    double getRatedVoltage() const { return ratedVoltage; }

    void setCapacity(double c) { capacity = c; }
    void setGridVoltage(double v) { gridVoltage = v; }
    void setRatedVoltage(double v) { ratedVoltage = v; }
};

#endif