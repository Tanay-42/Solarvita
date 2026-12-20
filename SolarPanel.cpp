#include "SolarPanel.h"
#include "Utils.h"
#include <iostream>
#include <iomanip>
#include <algorithm>

SolarPanel::SolarPanel(const std::string& id, const std::string& f, const std::string& loc, 
                       const std::string& date, int st,
                       double area, double eff, double deg, double output)
    : SolarDevice(id, f, loc, date, st),
      panelArea(area), efficiency(eff), degradation(deg), currentOutput(output) {}

double SolarPanel::calculateEfficiency() const {
    double maxOutput = panelArea * 1000.0 * efficiency;
    if (maxOutput <= 0) return 0.0;
    double e = currentOutput / maxOutput;
    if (e > 1.0) e = 1.0;
    return e;
}

bool SolarPanel::detectFault() const {
    double liveEff = calculateEfficiency();
    return (liveEff < 0.60 - Utils::faultTolerance) || (currentOutput < 0);
}

void SolarPanel::displayInfo() const {
    double liveEff = calculateEfficiency() * 100.0;
    double effPct = efficiency * 100.0;
    
    std::cout << "+----------+--------------+----------+------------------------+------------+--------+----------+----------+----------+----------+----------+\n";
    std::cout << "| DeviceId | Type         | Farm     | Location               | InstallDate| Status | PanelArea| RatedEff | Degrad.  | CurrOut  | LiveEff  |\n";
    std::cout << "|          |              |          |                        |            |        | (m2)     | (%)      | (%/year) | (W)      | (%)      |\n";
    std::cout << "+----------+--------------+----------+------------------------+------------+--------+----------+----------+----------+----------+----------+\n";
    std::cout << "| " << std::left << std::setw(8) << deviceId
              << " | " << std::setw(12) << "Panel"
              << " | " << std::setw(8) << farm
              << " | " << std::setw(22) << location
              << " | " << std::setw(10) << installDate
              << " | " << std::setw(6) << Utils::getStatusString(status)
              << " | " << std::right << std::setw(8) << std::fixed << std::setprecision(2) << panelArea
              << " | " << std::setw(8) << std::setprecision(2) << effPct
              << " | " << std::setw(8) << std::setprecision(2) << degradation
              << " | " << std::setw(8) << std::setprecision(2) << currentOutput
              << " | " << std::setw(8) << std::setprecision(2) << liveEff
              << " |\n";
    std::cout << "+----------+--------------+----------+------------------------+------------+--------+----------+----------+----------+----------+----------+\n";
}

void SolarPanel::saveToCSV(std::ofstream& file) const {
    file << deviceId << ",Panel," << farm << "," << location << "," << installDate << ","
         << status << ","
         << Utils::formatDouble(panelArea) << "," << Utils::formatDouble(efficiency) << ","
         << Utils::formatDouble(degradation) << "," << Utils::formatDouble(currentOutput) << ","
         << "0,0,0,0,0,0,0,0,0,0\n";
}
