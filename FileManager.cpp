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
#include <cstdio>
#include <memory>

namespace {
constexpr char csvHeader[] =
    "deviceId,deviceType,farm,location,installDate,status,"
    "panelArea,efficiency,degradation,currentOutput,"
    "capacityKW,tempThreshold,currentTemp,currentOutputKW,"
    "irradiance,temperature,windSpeed,"
    "gridVoltage,ratedVoltage,capacity";
}

bool FileManager::saveToCSV(const std::map<std::string, SolarDevice*>& devices, const std::string& filename) {
    const std::string temp = filename + ".tmp";
    std::ofstream file(temp);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file for writing: " << temp << "\n";
        return false;
    }

    file << csvHeader << '\n';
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
    if (std::remove(filename.c_str()) != 0 && errno != ENOENT) {
        std::cerr << "Error: Could not replace " << filename << "\n";
        std::remove(temp.c_str());
        return false;
    }
#endif
    if (std::rename(temp.c_str(), filename.c_str()) != 0) {
        std::cerr << "Error: Could not rename " << temp << " to " << filename << "\n";
        std::remove(temp.c_str());
        return false;
    }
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
    return tokens;
}

bool FileManager::loadFromCSV(std::map<std::string, SolarDevice*>& devices, const std::string& filename) {
    std::ifstream file(filename);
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
            int status = std::stoi(tokens[5]);
            
            if (!Utils::isValidDate(installDate)) {
                std::cerr << "Warning: Line " << lineNumber << " has invalid date. Skipping.\n";
                skippedCount++;
                continue;
            }
            
            std::unique_ptr<SolarDevice> device;
            
            if (deviceType == "Panel") {
                double panelArea = std::stod(tokens[6]);
                double efficiency = std::stod(tokens[7]);
                double degradation = std::stod(tokens[8]);
                double currentOutput = std::stod(tokens[9]);
                device = std::make_unique<SolarPanel>(deviceId, farm, location, installDate, status,
                                       panelArea, efficiency, degradation, currentOutput);
            }
            else if (deviceType == "Inverter") {
                double capacityKW = std::stod(tokens[10]);
                double tempThreshold = std::stod(tokens[11]);
                double currentTemp = std::stod(tokens[12]);
                double currentOutputKW = std::stod(tokens[13]);
                device = std::make_unique<Inverter>(deviceId, farm, location, installDate, status,
                                     capacityKW, tempThreshold, currentTemp, currentOutputKW);
            }
            else if (deviceType == "WeatherStation") {
                double irradiance = std::stod(tokens[14]);
                double temperature = std::stod(tokens[15]);
                double windSpeed = std::stod(tokens[16]);
                device = std::make_unique<WeatherStation>(deviceId, farm, location, installDate, status,
                                           irradiance, temperature, windSpeed);
            }
            else if (deviceType == "GridTieMeter") {
                double gridVoltage = std::stod(tokens[17]);
                double ratedVoltage = std::stod(tokens[18]);
                double capacity = std::stod(tokens[19]);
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
