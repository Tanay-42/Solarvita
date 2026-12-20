#include "WeatherStation.h"
#include "Utils.h"
#include <iostream>
#include <iomanip>
#include <algorithm>

WeatherStation::WeatherStation(const std::string& id, const std::string& f, const std::string& loc, 
                               const std::string& date, int st,
                               double irr, double temp, double wind)
    : SolarDevice(id, f, loc, date, st),
      irradiance(irr), temperature(temp), windSpeed(wind) {}

double WeatherStation::calculateEfficiency() const {
    double e = irradiance / 1000.0;
    if (e > 1.0) e = 1.0;
    return e;
}

bool WeatherStation::detectFault() const {
    return (irradiance < 0) || (temperature > 75.0) || (windSpeed > 25.0);
}

void WeatherStation::displayInfo() const {
    double effPct = calculateEfficiency() * 100.0;
    
    std::cout << "+----------+--------------+----------+------------------------+------------+--------+----------+----------+----------+----------+----------+\n";
    std::cout << "| DeviceId | Type         | Farm     | Location               | InstallDate| Status | Irrad.   | Temp.    | WindSpd  | Efficiency|          |\n";
    std::cout << "|          |              |          |                        |            |        | (W/m2)   | (C)      | (m/s)    | (%)       |          |\n";
    std::cout << "+----------+--------------+----------+------------------------+------------+--------+----------+----------+----------+----------+----------+\n";
    std::cout << "| " << std::left << std::setw(8) << deviceId
              << " | " << std::setw(12) << "WeatherStation"
              << " | " << std::setw(8) << farm
              << " | " << std::setw(22) << location
              << " | " << std::setw(10) << installDate
              << " | " << std::setw(6) << Utils::getStatusString(status)
              << " | " << std::right << std::setw(8) << std::fixed << std::setprecision(2) << irradiance
              << " | " << std::setw(8) << std::setprecision(2) << temperature
              << " | " << std::setw(8) << std::setprecision(2) << windSpeed
              << " | " << std::setw(8) << std::setprecision(2) << effPct
              << " | " << std::setw(8) << ""
              << " |\n";
    std::cout << "+----------+--------------+----------+------------------------+------------+--------+----------+----------+----------+----------+----------+\n";
}

void WeatherStation::saveToCSV(std::ofstream& file) const {
    file << deviceId << ",WeatherStation," << farm << "," << location << "," << installDate << ","
         << status << ","
         << "0,0,0,0,0,0,0,0,"
         << Utils::formatDouble(irradiance) << "," << Utils::formatDouble(temperature) << ","
         << Utils::formatDouble(windSpeed) << ","
         << "0,0,0\n";
}