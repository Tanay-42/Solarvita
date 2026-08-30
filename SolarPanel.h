#ifndef SOLARPANEL_H
#define SOLARPANEL_H

#include "SolarDevice.h"
#include <fstream>

class SolarPanel : public SolarDevice {
private:
    double panelArea;
    double efficiency;
    double degradation;
    double currentOutput;

public:
    SolarPanel(const std::string& id, const std::string& f, const std::string& loc, 
               const std::string& date, int st,
               double area, double eff, double deg, double output);
    
    double calculateEfficiency() const override;
    bool detectFault() const override;
    void displayInfo() const override;
    void saveToCSV(std::ofstream& file) const override;
    std::string getDeviceType() const override { return "Panel"; }

    double getPanelArea() const { return panelArea; }
    double getEfficiency() const { return efficiency; }
    double getDegradation() const { return degradation; }
    double getCurrentOutput() const { return currentOutput; }

    void setPanelArea(double a) { panelArea = a; }
    void setEfficiency(double e) { efficiency = e; }
    void setDegradation(double d) { degradation = d; }
    void setCurrentOutput(double o) { currentOutput = o; }
};

#endif