#ifndef SOLARFARMMANAGER_H
#define SOLARFARMMANAGER_H

#include <cstddef>
#include <map>
#include <deque>
#include <queue>
#include <vector>
#include <string>
#include "SolarDevice.h"
#include "SensorReading.h"
#include "FileManager.h"
#include "Utils.h"

struct MaintenanceTicket {
    std::string deviceId;
    std::string faultDescription;
    std::string timestamp;
    int priority;
    
    MaintenanceTicket(const std::string& id, const std::string& desc, const std::string& ts, int p)
        : deviceId(id), faultDescription(desc), timestamp(ts), priority(p) {}
    
    bool operator<(const MaintenanceTicket& other) const {
        return priority < other.priority;
    }
};

class SolarFarmManager {
private:
    std::map<std::string, SolarDevice*> devices;
    std::deque<SensorReading> readingLog;
    std::priority_queue<MaintenanceTicket> maintenanceTickets;
    
    void initializeDefaultDevices();
    std::string getFaultDescription(const SolarDevice* device) const;

public:
    SolarFarmManager();
    ~SolarFarmManager();
    SolarFarmManager(const SolarFarmManager&) = delete;
    SolarFarmManager& operator=(const SolarFarmManager&) = delete;

    std::size_t getDeviceCount() const;
    
    void listAllDevices() const;
    void searchByDeviceId(const std::string& id) const;
    void listByFarm(const std::string& farm) const;
    void listByType(const std::string& type) const;
    void updateStatus(const std::string& id, int newStatus);
    void addNewDevice();
    void ingestSensorReading();
    void generateAnalytics() const;
    void predictiveMaintenance();
    void generateReports() const;
    bool saveData(const std::string& filename) const;
    bool loadData(const std::string& filename);
    void applyReading(const SensorReading& reading);
    void displayMaintenanceTickets() const;
};

#endif
