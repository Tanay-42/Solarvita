#include "GridTieMeter.h"
#include "Utils.h"
#include <iostream>
#include <iomanip>
#include <cmath>

GridTieMeter::GridTieMeter(const std::string& id, const std::string& f, const std::string& loc, 
                           const std::string& date, int st,
                           double cap, double gridV, double ratedV)
    : SolarDevice(id, f, loc, date, st),
      capacity(cap), gridVoltage(gridV), ratedVoltage(ratedV) {}

double GridTieMeter::calculateEfficiency() const {
    if (ratedVoltage <= 0) return 0.0;
    double diff = std::abs(gridVoltage - ratedVoltage);
    double e = 1.0 - (diff / ratedVoltage);
    if (e < 0.0) e = 0.0;
    if (e > 1.0) e = 1.0;
    return e;
}

bool GridTieMeter::detectFault() const {
    if (ratedVoltage <= 0) return false;
    double diff = std::abs(gridVoltage - ratedVoltage);
    return (diff / ratedVoltage) > 0.10 + Utils::faultTolerance;
}

void GridTieMeter::displayInfo() const {
    double effPct = calculateEfficiency() * 100.0;
    
    std::cout << "+----------+--------------+----------+------------------------+------------+--------+----------+----------+----------+----------+----------+\n";
    std::cout << "| DeviceId | Type         | Farm     | Location               | InstallDate| Status | Cap(kW)  | GridVolt | RatedVolt| Efficiency|          |\n";
    std::cout << "|          |              |          |                        |            |        | (kW)     | (V)      | (V)      | (%)       |          |\n";
    std::cout << "+----------+--------------+----------+------------------------+------------+--------+----------+----------+----------+----------+----------+\n";
    std::cout << "| " << std::left << std::setw(8) << deviceId
              << " | " << std::setw(12) << "GridTieMeter"
              << " | " << std::setw(8) << farm
              << " | " << std::setw(22) << location
              << " | " << std::setw(10) << installDate
              << " | " << std::setw(6) << Utils::getStatusString(status)
              << " | " << std::right << std::setw(8) << std::fixed << std::setprecision(2) << capacity
              << " | " << std::setw(8) << std::setprecision(2) << gridVoltage
              << " | " << std::setw(8) << std::setprecision(2) << ratedVoltage
              << " | " << std::setw(8) << std::setprecision(2) << effPct
              << " | " << std::setw(8) << ""
              << " |\n";
    std::cout << "+----------+--------------+----------+------------------------+------------+--------+----------+----------+----------+----------+----------+\n";
}

void GridTieMeter::saveToCSV(std::ofstream& file) const {
    file << deviceId << ",GridTieMeter," << farm << "," << location << "," << installDate << ","
         << status << ","
         << "0,0,0,0,0,0,0,0,0,0,0,"
         << Utils::formatDouble(gridVoltage) << "," << Utils::formatDouble(ratedVoltage) << ","
         << Utils::formatDouble(capacity) << "\n";
}
