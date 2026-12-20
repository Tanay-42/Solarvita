#include "SolarFarmManager.h"
#include "SolarPanel.h"
#include "Inverter.h"
#include "WeatherStation.h"
#include "GridTieMeter.h"
#include "Utils.h"
#include "FileManager.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <limits>
#include <cmath>
#include <memory>
#include <set>

SolarFarmManager::SolarFarmManager() {
    initializeDefaultDevices();
}

SolarFarmManager::~SolarFarmManager() {
    for (auto& pair : devices) {
        delete pair.second;
    }
    devices.clear();
}

void SolarFarmManager::initializeDefaultDevices() {
    std::vector<std::unique_ptr<SolarDevice>> defaults;
    defaults.push_back(std::make_unique<SolarPanel>("DEV001", "Ambattur", "Block-A", "2023-01-15", STATUS_ACTIVE,
                                      2.50, 0.18, 0.50, 380.0));
    defaults.push_back(std::make_unique<SolarPanel>("DEV002", "Ambattur", "Block-B", "2023-01-20", STATUS_ACTIVE,
                                      2.50, 0.18, 0.50, 420.0));
    defaults.push_back(std::make_unique<Inverter>("DEV003", "Ambattur", "Inverter Room-1", "2023-02-01", STATUS_ACTIVE,
                                    25.0, 60.0, 42.0, 18.5));
    defaults.push_back(std::make_unique<WeatherStation>("DEV004", "Ambattur", "Met Tower", "2023-02-10", STATUS_ACTIVE,
                                          850.0, 32.0, 4.5));

    defaults.push_back(std::make_unique<SolarPanel>("DEV005", "Coimbatore", "Ground Array-1", "2023-03-01", STATUS_ACTIVE,
                                      2.50, 0.19, 0.45, 410.0));
    defaults.push_back(std::make_unique<SolarPanel>("DEV006", "Coimbatore", "Ground Array-2", "2023-03-05", STATUS_ACTIVE,
                                      2.50, 0.19, 0.45, 395.0));
    defaults.push_back(std::make_unique<Inverter>("DEV007", "Coimbatore", "Inverter House", "2023-03-10", STATUS_ACTIVE,
                                    30.0, 55.0, 38.0, 22.0));
    defaults.push_back(std::make_unique<WeatherStation>("DEV008", "Coimbatore", "Sensor Tower", "2023-03-15", STATUS_ACTIVE,
                                          920.0, 29.0, 3.2));
    defaults.push_back(std::make_unique<GridTieMeter>("DEV009", "Coimbatore", "Grid Connection Point", "2023-04-15", STATUS_ACTIVE,
                                        100.0, 228.0, 230.0));

    defaults.push_back(std::make_unique<SolarPanel>("DEV010", "Madurai", "Rooftop-North", "2023-05-01", STATUS_ACTIVE,
                                      2.50, 0.17, 0.60, 350.0));
    defaults.push_back(std::make_unique<Inverter>("DEV011", "Madurai", "Central Inverter", "2023-05-10", STATUS_ACTIVE,
                                    20.0, 65.0, 45.0, 15.0));
    defaults.push_back(std::make_unique<GridTieMeter>("DEV012", "Madurai", "Substation", "2023-05-20", STATUS_ACTIVE,
                                        80.0, 232.0, 230.0));

    for (const auto& device : defaults) devices.emplace(device->getDeviceId(), device.get());
    for (auto& device : defaults) device.release();
}

std::string SolarFarmManager::getFaultDescription(const SolarDevice* device) const {
    std::string type = device->getDeviceType();
    if (type == "Panel") {
        const SolarPanel* panel = static_cast<const SolarPanel*>(device);
        if (panel->getCurrentOutput() < 0) {
            return "Negative output: " + Utils::formatDouble(panel->getCurrentOutput()) + "W";
        }
        const double liveEff = panel->calculateEfficiency();
        if (liveEff < 0.60 - Utils::faultTolerance) {
            return "Low efficiency: " + Utils::formatDouble(liveEff * 100.0) + "%";
        }
    }
    else if (type == "Inverter") {
        const Inverter* inv = static_cast<const Inverter*>(device);
        if (inv->getCurrentTemp() > inv->getTempThreshold()) {
            return "Overheating: " + Utils::formatDouble(inv->getCurrentTemp()) + "C > " +
                   Utils::formatDouble(inv->getTempThreshold()) + "C";
        }
    }
    else if (type == "WeatherStation") {
        const WeatherStation* ws = static_cast<const WeatherStation*>(device);
        if (ws->getIrradiance() < 0) {
            return "Negative irradiance: " + Utils::formatDouble(ws->getIrradiance());
        }
        if (ws->getTemperature() > 75.0) {
            return "High temperature: " + Utils::formatDouble(ws->getTemperature()) + "C";
        }
        if (ws->getWindSpeed() > 25.0) {
            return "High wind speed: " + Utils::formatDouble(ws->getWindSpeed()) + "m/s";
        }
    }
    else if (type == "GridTieMeter") {
        const GridTieMeter* gtm = static_cast<const GridTieMeter*>(device);
        double diff = std::fabs(gtm->getGridVoltage() - gtm->getRatedVoltage());
        const double deviation = diff / gtm->getRatedVoltage();
        if (deviation > 0.10 + Utils::faultTolerance) {
            return "Voltage deviation: " + Utils::formatDouble(deviation * 100.0) + "%";
        }
    }
    return "Unknown fault";
}

void SolarFarmManager::listAllDevices() const {
    if (devices.empty()) {
        std::cout << "No devices registered.\n";
        return;
    }
    
    for (const auto& pair : devices) {
        pair.second->displayInfo();
        std::cout << "\n";
    }
}

void SolarFarmManager::searchByDeviceId(const std::string& id) const {
    auto it = devices.find(id);
    if (it != devices.end()) {
        it->second->displayInfo();
    } else {
        std::cout << "Device not found: " << id << "\n";
    }
}

void SolarFarmManager::listByFarm(const std::string& farm) const {
    bool found = false;
    for (const auto& pair : devices) {
        if (pair.second->getFarm() == farm) {
            if (!found) {
                std::cout << "Devices in farm: " << farm << "\n";
                found = true;
            }
            pair.second->displayInfo();
            std::cout << "\n";
        }
    }
    if (!found) {
        std::cout << "No devices found in farm: " << farm << "\n";
    }
}

void SolarFarmManager::listByType(const std::string& type) const {
    bool found = false;
    for (const auto& pair : devices) {
        if (pair.second->getDeviceType() == type) {
            if (!found) {
                std::cout << "Devices of type: " << type << "\n";
                found = true;
            }
            pair.second->displayInfo();
            std::cout << "\n";
        }
    }
    if (!found) {
        std::cout << "No devices found of type: " << type << "\n";
    }
}

void SolarFarmManager::updateStatus(const std::string& id, int newStatus) {
    auto it = devices.find(id);
    if (it != devices.end()) {
        if (newStatus >= STATUS_ACTIVE && newStatus <= STATUS_MAINT) {
            it->second->setStatus(newStatus);
            std::cout << "Status updated for " << id << " to " << Utils::getStatusString(newStatus) << "\n";
            if (newStatus == STATUS_ACTIVE) {
                std::priority_queue<MaintenanceTicket> kept;
                auto pending = maintenanceTickets;
                while (!pending.empty()) {
                    if (pending.top().deviceId != id) kept.push(pending.top());
                    pending.pop();
                }
                const auto resolved = maintenanceTickets.size() - kept.size();
                maintenanceTickets.swap(kept);
                std::cout << resolved << " maintenance ticket" << (resolved == 1 ? "" : "s")
                          << " resolved for " << id << ".\n";
            }
        } else {
            std::cout << "Invalid status value. Must be 0 (Active), 1 (Faulty), or 2 (Maintenance).\n";
        }
    } else {
        std::cout << "Device not found: " << id << "\n";
    }
}

namespace {
bool isBack(const std::string& input) {
    return input == "b" || input == "back";
}

bool readDeviceText(const std::string& prompt, std::string& value) {
    while (true) {
        value = Utils::readNonEmptyLine(prompt);
        if (isBack(value)) return false;
        if (Utils::isCsvSafeText(value)) return true;
        std::cout << "Commas, double quotes and line breaks are not allowed. Please try again.\n";
    }
}

bool parseDeviceNumber(const std::string& input, int& value) {
    std::istringstream stream(input);
    return stream >> value && stream.eof();
}

bool parseDeviceNumber(const std::string& input, double& value) {
    return Utils::parseFiniteNumber(input, value);
}

template<typename T>
bool readDeviceNumber(const std::string& prompt, Utils::Range range, T& value) {
    while (true) {
        std::string input = Utils::readNonEmptyLine(prompt);
        if (isBack(input)) return false;
        if (parseDeviceNumber(input, value) && range.contains(value)) return true;
        std::cout << "Invalid value. Enter a number between " << range.min
                  << " and " << range.max << ".\n";
    }
}
}

void SolarFarmManager::addNewDevice() {
    std::cout << "\n=== Add New Device ===\n";
    std::cout << "(Enter b or back at any time to go back)\n";
    
    std::string deviceId;
    if (!readDeviceText("Enter Device ID: ", deviceId)) return;
    if (devices.find(deviceId) != devices.end()) {
        std::cout << "Device ID already exists.\n";
        return;
    }
    
    std::string deviceType;
    while (true) {
        std::cout << "\nSelect Device Type:\n";
        std::cout << "1. Panel\n";
        std::cout << "2. Inverter\n";
        std::cout << "3. WeatherStation\n";
        std::cout << "4. GridTieMeter\n";
        std::string choice = Utils::readNonEmptyLine("Enter choice (1-4): ");
        if (isBack(choice)) return;
        if (choice == "1") { deviceType = "Panel"; break; }
        if (choice == "2") { deviceType = "Inverter"; break; }
        if (choice == "3") { deviceType = "WeatherStation"; break; }
        if (choice == "4") { deviceType = "GridTieMeter"; break; }
        std::cout << "Invalid choice. Please enter 1, 2, 3 or 4.\n";
    }
    
    std::string farm;
    if (!readDeviceText("Enter Farm (City): ", farm)) return;
    std::string location;
    if (!readDeviceText("Enter Location (Place where device is installed): ", location)) return;
    
    std::string installDate;
    while (true) {
        installDate = Utils::readNonEmptyLine("Enter Install Date (YYYY-MM-DD): ");
        if (isBack(installDate)) return;
        if (Utils::isValidDate(installDate)) break;
        std::cout << "Invalid date. Please enter a valid date in YYYY-MM-DD format.\n";
    }
    
    int status;
    if (!readDeviceNumber("Enter Status (0=Active, 1=Faulty, 2=Maintenance): ", {0, 2}, status)) return;

    std::unique_ptr<SolarDevice> device;
    
    if (deviceType == "Panel") {
        double panelArea;
        if (!readDeviceNumber("Enter Panel Area (m2) (for example: 3.5): ",
                              Utils::panelArea, panelArea)) return;
        double efficiency;
        if (!readDeviceNumber("Enter Rated Efficiency (0.05-0.25) (for example: 0.18): ",
                              Utils::ratedEfficiency, efficiency)) return;
        double degradation;
        if (!readDeviceNumber("Enter Degradation (%/year) (for example: 0.5): ",
                              Utils::degradation, degradation)) return;
        double currentOutput;
        if (!readDeviceNumber("Enter Current Output (W) (for example: 400): ",
                              {0, 20000}, currentOutput)) return;
        
        device = std::make_unique<SolarPanel>(deviceId, farm, location, installDate, status,
                               panelArea, efficiency, degradation, currentOutput);
    }
    else if (deviceType == "Inverter") {
        double capacityKW;
        if (!readDeviceNumber("Enter Capacity (kW) (for example: 25): ",
                              Utils::capacityKW, capacityKW)) return;
        double tempThreshold;
        if (!readDeviceNumber("Enter Temperature Threshold (C) (for example: 60): ",
                              Utils::tempThreshold, tempThreshold)) return;
        double currentTemp;
        if (!readDeviceNumber("Enter Current Temperature (C) (for example: 42): ",
                              {0, 100}, currentTemp)) return;
        double currentOutputKW;
        if (!readDeviceNumber("Enter Current Output (kW) (for example: 18.5): ",
                              {0, 500}, currentOutputKW)) return;
        
        device = std::make_unique<Inverter>(deviceId, farm, location, installDate, status,
                             capacityKW, tempThreshold, currentTemp, currentOutputKW);
    }
    else if (deviceType == "WeatherStation") {
        double irradiance;
        if (!readDeviceNumber("Enter Irradiance (W/m2) (for example: 850): ",
                              {0, 1500}, irradiance)) return;
        double temperature;
        if (!readDeviceNumber("Enter Temperature (C) (for example: 32): ",
                              {-10, 60}, temperature)) return;
        double windSpeed;
        if (!readDeviceNumber("Enter Wind Speed (m/s) (for example: 4.5): ",
                              {0, 40}, windSpeed)) return;
        
        device = std::make_unique<WeatherStation>(deviceId, farm, location, installDate, status,
                                   irradiance, temperature, windSpeed);
    }
    else if (deviceType == "GridTieMeter") {
        double capacity;
        if (!readDeviceNumber("Enter Capacity (kW) (for example: 100): ",
                              Utils::capacityKW, capacity)) return;
        double gridVoltage;
        if (!readDeviceNumber("Enter Grid Voltage (V) (for example: 228): ",
                              {100, 500}, gridVoltage)) return;
        double ratedVoltage;
        if (!readDeviceNumber("Enter Rated Voltage (V) (for example: 230): ",
                              Utils::ratedVoltage, ratedVoltage)) return;
        
        device = std::make_unique<GridTieMeter>(deviceId, farm, location, installDate, status,
                                 capacity, gridVoltage, ratedVoltage);
    }
    
    if (device && devices.emplace(deviceId, device.get()).second) {
        device.release();
        std::cout << "Device added successfully.\n";
        std::cout << "Use Save / Load CSV to save your changes.\n";
    }
}

void SolarFarmManager::ingestSensorReading() {
    std::cout << "\n=== Ingest Sensor Reading ===\n";
    
    std::string deviceId = Utils::readNonEmptyLine("Enter Device ID: ");
    auto it = devices.find(deviceId);
    if (it == devices.end()) {
        std::cout << "Device not found: " << deviceId << "\n";
        return;
    }
    
    SolarDevice* device = it->second;
    std::string type = device->getDeviceType();
    std::string param;
    double value = 0.0;
    std::string timestamp = Utils::getCurrentTimestamp();
    
    if (type == "Panel") {
        std::cout << "Available parameters: currentOutput\n";
        param = Utils::readNonEmptyLine("Enter parameter name: ");
        if (param != "currentOutput") {
            std::cout << "Invalid parameter for Panel. Use: currentOutput\n";
            return;
        }
        value = Utils::readSignedDouble("Enter value (W): ");
        static_cast<SolarPanel*>(device)->setCurrentOutput(value);
    }
    else if (type == "Inverter") {
        std::cout << "Available parameters: currentTemp, currentOutputKW\n";
        param = Utils::readNonEmptyLine("Enter parameter name: ");
        if (param == "currentTemp") {
            value = Utils::readNonNegativeDouble("Enter value (C): ");
            static_cast<Inverter*>(device)->setCurrentTemp(value);
        }
        else if (param == "currentOutputKW") {
            value = Utils::readNonNegativeDouble("Enter value (kW): ");
            static_cast<Inverter*>(device)->setCurrentOutputKW(value);
        }
        else {
            std::cout << "Invalid parameter for Inverter. Use: currentTemp or currentOutputKW\n";
            return;
        }
    }
    else if (type == "WeatherStation") {
        std::cout << "Available parameters: irradiance, temperature, windSpeed\n";
        param = Utils::readNonEmptyLine("Enter parameter name: ");
        if (param == "irradiance") {
            value = Utils::readSignedDouble("Enter value (W/m2): ");
            static_cast<WeatherStation*>(device)->setIrradiance(value);
        }
        else if (param == "temperature") {
            value = Utils::readSignedDouble("Enter value (C): ");
            static_cast<WeatherStation*>(device)->setTemperature(value);
        }
        else if (param == "windSpeed") {
            value = Utils::readNonNegativeDouble("Enter value (m/s): ");
            static_cast<WeatherStation*>(device)->setWindSpeed(value);
        }
        else {
            std::cout << "Invalid parameter for WeatherStation. Use: irradiance, temperature, or windSpeed\n";
            return;
        }
    }
    else if (type == "GridTieMeter") {
        std::cout << "Available parameters: gridVoltage\n";
        param = Utils::readNonEmptyLine("Enter parameter name: ");
        if (param != "gridVoltage") {
            std::cout << "Invalid parameter for GridTieMeter. Use: gridVoltage\n";
            return;
        }
        value = Utils::readNonNegativeDouble("Enter value (V): ");
        static_cast<GridTieMeter*>(device)->setGridVoltage(value);
    }
    
    SensorReading reading(deviceId, param, value, timestamp);
    readingLog.push_back(reading);
    if (readingLog.size() > 1000) {
        readingLog.pop_front();
    }
    
    std::cout << "Reading recorded: " << deviceId << " - " << param << " = " << value << "\n";
}

void SolarFarmManager::applyReading(const SensorReading& reading) {
    if (!std::isfinite(reading.getValue())) {
        std::cerr << "Error: Reading for " << reading.getDeviceId() << " must be finite.\n";
        return;
    }
    auto it = devices.find(reading.getDeviceId());
    if (it != devices.end()) {
        SolarDevice* device = it->second;
        std::string type = device->getDeviceType();
        std::string param = reading.getParameterName();
        double value = reading.getValue();
        
        if (type == "Panel" && param == "currentOutput") {
            static_cast<SolarPanel*>(device)->setCurrentOutput(value);
        }
        else if (type == "Inverter") {
            if (param == "currentTemp") {
                static_cast<Inverter*>(device)->setCurrentTemp(value);
            }
            else if (param == "currentOutputKW") {
                static_cast<Inverter*>(device)->setCurrentOutputKW(value);
            }
        }
        else if (type == "WeatherStation") {
            if (param == "irradiance") {
                static_cast<WeatherStation*>(device)->setIrradiance(value);
            }
            else if (param == "temperature") {
                static_cast<WeatherStation*>(device)->setTemperature(value);
            }
            else if (param == "windSpeed") {
                static_cast<WeatherStation*>(device)->setWindSpeed(value);
            }
        }
        else if (type == "GridTieMeter" && param == "gridVoltage") {
            static_cast<GridTieMeter*>(device)->setGridVoltage(value);
        }
    }
}

void SolarFarmManager::generateAnalytics() const {
    std::cout << "\n=== ANALYTICS DASHBOARD ===\n";
    
    int totalDevices = devices.size();
    int activeCount = 0, faultyCount = 0, maintCount = 0;
    int panelCount = 0, inverterCount = 0, wsCount = 0, gtmCount = 0;
    double totalPanelOutput = 0, totalInverterOutput = 0;
    int panelUnderperf = 0, inverterUnderperf = 0;
    
    for (const auto& pair : devices) {
        const SolarDevice* device = pair.second;
        int status = device->getStatus();
        if (status == STATUS_ACTIVE) activeCount++;
        else if (status == STATUS_FAULTY) faultyCount++;
        else if (status == STATUS_MAINT) maintCount++;
        
        std::string type = device->getDeviceType();
        if (type == "Panel") {
            panelCount++;
            const SolarPanel* panel = static_cast<const SolarPanel*>(device);
            totalPanelOutput += panel->getCurrentOutput();
            if (panel->calculateEfficiency() < 0.60 - Utils::faultTolerance) panelUnderperf++;
        }
        else if (type == "Inverter") {
            inverterCount++;
            const Inverter* inv = static_cast<const Inverter*>(device);
            totalInverterOutput += inv->getCurrentOutputKW();
            if (inv->calculateEfficiency() < 0.80 - Utils::faultTolerance) inverterUnderperf++;
        }
        else if (type == "WeatherStation") wsCount++;
        else if (type == "GridTieMeter") gtmCount++;
    }
    
    std::cout << "\n--- Device Summary ---\n";
    std::cout << "Total Devices: " << totalDevices << "\n";
    std::cout << "  Active: " << activeCount << " | Faulty: " << faultyCount << " | Maintenance: " << maintCount << "\n";
    std::cout << "  Panels: " << panelCount << " | Inverters: " << inverterCount 
              << " | WeatherStations: " << wsCount << " | GridTieMeters: " << gtmCount << "\n";
    
    std::cout << "\n--- Direct Yield ---\n";
    std::cout << "Total Panel Output: " << std::fixed << std::setprecision(2) << totalPanelOutput << " W\n";
    std::cout << "Total Inverter Output: " << std::fixed << std::setprecision(2) << totalInverterOutput << " kW\n";
    
    std::cout << "\n--- Under-performance ---\n";
    std::cout << "Panels under 60% efficiency: " << panelUnderperf << "\n";
    std::cout << "Inverters under 80% efficiency: " << inverterUnderperf << "\n";
    
    std::cout << "\n--- Farm-wise Breakdown ---\n";
    std::map<std::string, int> farmCounts;
    for (const auto& pair : devices) {
        farmCounts[pair.second->getFarm()]++;
    }
    for (const auto& fc : farmCounts) {
        std::cout << "  " << fc.first << ": " << fc.second << " devices\n";
    }
}

void SolarFarmManager::predictiveMaintenance() {
    std::cout << "\n=== PREDICTIVE MAINTENANCE ===\n";

    std::set<std::string> ticketed;
    auto pending = maintenanceTickets;
    while (!pending.empty()) {
        ticketed.insert(pending.top().deviceId);
        pending.pop();
    }

    int ticketsCreated = 0;
    for (auto& pair : devices) {
        SolarDevice* device = pair.second;
        if (device->getStatus() == STATUS_FAULTY) continue;
        
        if (device->detectFault()) {
            if (ticketed.count(device->getDeviceId())) {
                device->setStatus(STATUS_FAULTY);
                continue;
            }
            std::string desc = getFaultDescription(device);
            std::string timestamp = Utils::getCurrentTimestamp();
            int priority = (device->getDeviceType() == "Inverter" || device->getDeviceType() == "GridTieMeter") ? 2 : 1;
            
            MaintenanceTicket ticket(device->getDeviceId(), desc, timestamp, priority);
            maintenanceTickets.push(ticket);
            device->setStatus(STATUS_FAULTY);
            ticketsCreated++;
            
            std::cout << "FAULT DETECTED: " << device->getDeviceId() << " (" << device->getDeviceType() << ")\n";
            std::cout << "  Reason: " << desc << "\n";
            std::cout << "  Ticket created with priority " << priority << "\n";
        }
    }
    
    if (ticketsCreated == 0) {
        std::cout << "No new faults detected.\n";
    } else {
        std::cout << "\nTotal tickets created: " << ticketsCreated << "\n";
    }
}

void SolarFarmManager::generateReports() const {
    std::cout << "\n=== GENERATE REPORTS ===\n";
    std::cout << "1. Console Report\n";
    std::cout << "2. CSV Export\n";
    int choice = Utils::readIntInRange("Select option: ", 1, 2);
    
    if (choice == 1) {
        generateAnalytics();
        
        std::cout << "\n--- Maintenance Tickets ---\n";
        if (maintenanceTickets.empty()) {
            std::cout << "No maintenance tickets.\n";
        } else {
            std::priority_queue<MaintenanceTicket> temp = maintenanceTickets;
            while (!temp.empty()) {
                const MaintenanceTicket& t = temp.top();
                std::cout << "  [" << t.priority << "] " << t.deviceId << " - " 
                          << t.faultDescription << " (" << t.timestamp << ")\n";
                temp.pop();
            }
        }
        
        std::cout << "\n--- Recent Sensor Readings (last 10) ---\n";
        if (readingLog.empty()) {
            std::cout << "No readings recorded.\n";
        } else {
            int count = 0;
            for (auto it = readingLog.rbegin(); it != readingLog.rend() && count < 10; ++it, ++count) {
                std::cout << "  " << it->getTimestamp() << " | " << it->getDeviceId() 
                          << " | " << it->getParameterName() << " = " << it->getValue() << "\n";
            }
        }
    }
    else if (choice == 2) {
        std::string filename = Utils::readNonEmptyLine("Enter CSV filename: ");
        FileManager::saveToCSV(devices, filename);
    }
}

std::size_t SolarFarmManager::getDeviceCount() const {
    return devices.size();
}

bool SolarFarmManager::saveData(const std::string& filename) const {
    return FileManager::saveToCSV(devices, filename);
}

bool SolarFarmManager::loadData(const std::string& filename) {
    struct DeviceBatch {
        std::map<std::string, SolarDevice*> entries;
        ~DeviceBatch() {
            for (const auto& entry : entries) delete entry.second;
        }
    } batch;

    if (!FileManager::loadFromCSV(batch.entries, filename)) return false;

    auto sameDevice = [&](const std::string& id) {
        auto old = devices.find(id);
        auto next = batch.entries.find(id);
        return old != devices.end() && next != batch.entries.end() &&
               old->second->getDeviceType() == next->second->getDeviceType();
    };
    std::deque<SensorReading> keptReadings;
    for (const auto& reading : readingLog) {
        if (sameDevice(reading.getDeviceId())) keptReadings.push_back(reading);
    }
    std::priority_queue<MaintenanceTicket> keptTickets;
    auto pending = maintenanceTickets;
    while (!pending.empty()) {
        if (sameDevice(pending.top().deviceId)) keptTickets.push(pending.top());
        pending.pop();
    }
    devices.swap(batch.entries);
    readingLog.swap(keptReadings);
    maintenanceTickets.swap(keptTickets);
    return true;
}

void SolarFarmManager::displayMaintenanceTickets() const {
    std::cout << "\n=== MAINTENANCE TICKETS ===\n";
    if (maintenanceTickets.empty()) {
        std::cout << "No tickets.\n";
        return;
    }
    
    std::priority_queue<MaintenanceTicket> temp = maintenanceTickets;
    while (!temp.empty()) {
        const MaintenanceTicket& t = temp.top();
        std::cout << "Priority: " << t.priority << " | Device: " << t.deviceId 
                  << " | " << t.faultDescription << " | " << t.timestamp << "\n";
        temp.pop();
    }
}
