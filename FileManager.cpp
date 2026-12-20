#include "FileManager.h"
#include "SolarPanel.h"
#include "Inverter.h"
#include "WeatherStation.h"
#include "GridTieMeter.h"
#include "Utils.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cerrno>
#include <cmath>
#include <iomanip>
#include <stdexcept>
#include <cstdio>
#include <memory>

namespace {
constexpr char csvHeader[] =
    "deviceId,deviceType,farm,location,installDate,status,"
    "panelArea,efficiency,degradation,currentOutput,"
    "capacityKW,tempThreshold,currentTemp,currentOutputKW,"
    "irradiance,temperature,windSpeed,"
    "gridVoltage,ratedVoltage,capacity";

double parseNumber(const std::string& token) {
    std::size_t pos;
    double value = std::stod(token, &pos);
    if (pos != token.size() || !std::isfinite(value))
        throw std::invalid_argument("invalid number");
    return value;
}

double parseConfig(const std::string& token, Utils::Range range) {
    double value = parseNumber(token);
    if (!range.contains(value)) throw std::out_of_range("configuration out of range");
    return value;
}
}

bool FileManager::saveToCSV(const std::map<std::string, SolarDevice*>& devices, const std::string& filename) {
    const std::string temp = filename + ".tmp";
    std::ofstream file(temp);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file for writing: " << temp << "\n";
        return false;
    }

    file << csvHeader << '\n' << std::setprecision(15);
    for (const auto& pair : devices) {
        pair.second->saveToCSV(file);
    }

    const bool written = file.good();
    file.close();
    if (!written || !file.good()) {
        std::cerr << "Error: Could not write " << temp << "\n";
        std::remove(temp.c_str());
        return false;
    }

#ifdef _WIN32
    const std::string backup = filename + ".bak";
    std::FILE* target = std::fopen(filename.c_str(), "rb");
    const bool exists = target != nullptr;
    if (!exists && errno != ENOENT) {
        std::cerr << "Error: Cannot replace " << filename << "\n";
        std::remove(temp.c_str());
        return false;
    }
    if (exists) {
        std::fclose(target);
        if ((std::remove(backup.c_str()) != 0 && errno != ENOENT) ||
            std::rename(filename.c_str(), backup.c_str()) != 0) {
            std::cerr << "Error: Could not back up " << filename << " to " << backup << "\n";
            std::remove(temp.c_str());
            return false;
        }
    }
#endif
    if (std::rename(temp.c_str(), filename.c_str()) != 0) {
        std::cerr << "Error: Could not rename " << temp << " to " << filename << "\n";
#ifdef _WIN32
        if (exists && std::rename(backup.c_str(), filename.c_str()) != 0)
            std::cerr << "Error: Restore failed. Previous data is in " << backup << "\n";
#endif
        std::remove(temp.c_str());
        return false;
    }
#ifdef _WIN32
    if (exists && std::remove(backup.c_str()) != 0)
        std::cerr << "Warning: Could not remove " << backup << "\n";
#endif
    std::cout << "Data saved to " << filename << "\n";
    return true;
}

std::vector<std::string> FileManager::split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    while (std::getline(ss, token, delimiter)) {
        tokens.push_back(token);
    }
    if (!str.empty() && str.back() == delimiter) tokens.emplace_back();
    return tokens;
}

bool FileManager::loadFromCSV(std::map<std::string, SolarDevice*>& devices, const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file for reading: " << filename << "\n";
        return false;
    }

    std::string line;
    if (!std::getline(file, line)) {
        std::cerr << "Error: Empty or unreadable CSV file: " << filename << "\n";
        return false;
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line != csvHeader) {
        std::cerr << "Error: Invalid CSV header in " << filename << "\n";
        return false;
    }

    int lineNumber = 1;
    int loadedCount = 0;
    int skippedCount = 0;
    
    while (std::getline(file, line)) {
        lineNumber++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        
        std::vector<std::string> tokens = split(line, ',');
        if (tokens.size() != 20) {
            std::cerr << "Warning: Line " << lineNumber << " has " << tokens.size() << " columns (expected 20). Skipping.\n";
            skippedCount++;
            continue;
        }
        
        try {
            std::string deviceId = tokens[0];
            if (devices.count(deviceId)) {
                std::cerr << "Warning: Line " << lineNumber << " has duplicate device ID: "
                          << deviceId << ". Skipping.\n";
                skippedCount++;
                continue;
            }
            std::string deviceType = tokens[1];
            std::string farm = tokens[2];
            std::string location = tokens[3];
            std::string installDate = tokens[4];
            if (deviceId.empty()) throw std::invalid_argument("empty device ID");
            std::size_t pos;
            int status = std::stoi(tokens[5], &pos);
            if (pos != tokens[5].size() || status < 0 || status > 2)
                throw std::invalid_argument("invalid status");
            
            if (!Utils::isValidDate(installDate)) {
                std::cerr << "Warning: Line " << lineNumber << " has invalid date. Skipping.\n";
                skippedCount++;
                continue;
            }
            
            std::unique_ptr<SolarDevice> device;
            
            if (deviceType == "Panel") {
                double panelArea = parseConfig(tokens[6], Utils::panelArea);
                double efficiency = parseConfig(tokens[7], Utils::ratedEfficiency);
                double degradation = parseConfig(tokens[8], Utils::degradation);
                double currentOutput = parseNumber(tokens[9]);
                device = std::make_unique<SolarPanel>(deviceId, farm, location, installDate, status,
                                       panelArea, efficiency, degradation, currentOutput);
            }
            else if (deviceType == "Inverter") {
                double capacityKW = parseConfig(tokens[10], Utils::capacityKW);
                double tempThreshold = parseConfig(tokens[11], Utils::tempThreshold);
                double currentTemp = parseNumber(tokens[12]);
                double currentOutputKW = parseNumber(tokens[13]);
                device = std::make_unique<Inverter>(deviceId, farm, location, installDate, status,
                                     capacityKW, tempThreshold, currentTemp, currentOutputKW);
            }
            else if (deviceType == "WeatherStation") {
                double irradiance = parseNumber(tokens[14]);
                double temperature = parseNumber(tokens[15]);
                double windSpeed = parseNumber(tokens[16]);
                device = std::make_unique<WeatherStation>(deviceId, farm, location, installDate, status,
                                           irradiance, temperature, windSpeed);
            }
            else if (deviceType == "GridTieMeter") {
                double gridVoltage = parseNumber(tokens[17]);
                double ratedVoltage = parseConfig(tokens[18], Utils::ratedVoltage);
                double capacity = parseConfig(tokens[19], Utils::capacityKW);
                device = std::make_unique<GridTieMeter>(deviceId, farm, location, installDate, status,
                                         capacity, gridVoltage, ratedVoltage);
            }
            else {
                std::cerr << "Warning: Line " << lineNumber << " has unknown device type: " << deviceType << ". Skipping.\n";
                skippedCount++;
                continue;
            }
            
            devices.emplace(deviceId, device.get());
            device.release();
            loadedCount++;
        }
        catch (const std::bad_alloc&) {
            throw;
        }
        catch (const std::exception& e) {
            std::cerr << "Warning: Line " << lineNumber << " parse error: " << e.what() << ". Skipping.\n";
            skippedCount++;
        }
    }
    
    if (file.bad() || !file.eof()) {
        std::cerr << "Error: Could not finish reading " << filename << "\n";
        return false;
    }
    file.close();
    std::cout << "Loaded " << loadedCount << " devices from " << filename;
    if (skippedCount > 0) {
        std::cout << " (" << skippedCount << " lines skipped)";
    }
    std::cout << "\n";
    return true;
}
