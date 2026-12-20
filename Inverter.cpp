#include "Inverter.h"
#include "Utils.h"
#include <iostream>
#include <iomanip>

Inverter::Inverter(const std::string& id, const std::string& f, const std::string& loc, 
                   const std::string& date, int st,
                   double cap, double threshold, double temp, double output)
    : SolarDevice(id, f, loc, date, st),
      capacityKW(cap), tempThreshold(threshold), currentTemp(temp), currentOutputKW(output) {}

double Inverter::calculateEfficiency() const {
    if (capacityKW <= 0) return 0.0;
    double e = currentOutputKW / capacityKW;
    if (e > 1.0) e = 1.0;
    return e;
}

bool Inverter::detectFault() const {
    return currentTemp > tempThreshold;
}

void Inverter::displayInfo() const {
    double effPct = calculateEfficiency() * 100.0;
    
    std::cout << "+----------+--------------+----------+------------------------+------------+--------+----------+----------+----------+----------+----------+\n";
    std::cout << "| DeviceId | Type         | Farm     | Location               | InstallDate| Status | Cap(kW)  | TempThr. | CurTemp  | Out(kW)  | Efficiency|\n";
    std::cout << "|          |              |          |                        |            |        | (kW)     | (C)      | (C)      | (kW)     | (%)       |\n";
    std::cout << "+----------+--------------+----------+------------------------+------------+--------+----------+----------+----------+----------+----------+\n";
    std::cout << "| " << std::left << std::setw(8) << deviceId
              << " | " << std::setw(12) << "Inverter"
              << " | " << std::setw(8) << farm
              << " | " << std::setw(22) << location
              << " | " << std::setw(10) << installDate
              << " | " << std::setw(6) << Utils::getStatusString(status)
              << " | " << std::right << std::setw(8) << std::fixed << std::setprecision(2) << capacityKW
              << " | " << std::setw(8) << std::setprecision(2) << tempThreshold
              << " | " << std::setw(8) << std::setprecision(2) << currentTemp
              << " | " << std::setw(8) << std::setprecision(2) << currentOutputKW
              << " | " << std::setw(8) << std::setprecision(2) << effPct
              << " |\n";
    std::cout << "+----------+--------------+----------+------------------------+------------+--------+----------+----------+----------+----------+----------+\n";
}

void Inverter::saveToCSV(std::ofstream& file) const {
    file << deviceId << ",Inverter," << farm << "," << location << "," << installDate << ","
         << status << ","
         << "0,0,0,0,"
         << Utils::formatDouble(capacityKW) << "," << Utils::formatDouble(tempThreshold) << ","
         << Utils::formatDouble(currentTemp) << "," << Utils::formatDouble(currentOutputKW) << ","
         << "0,0,0,0,0,0\n";
}