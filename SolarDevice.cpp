#include "SolarDevice.h"
#include "Utils.h"
#include <iostream>
#include <iomanip>

SolarDevice::SolarDevice(const std::string& id, const std::string& f, const std::string& loc, 
                         const std::string& date, int st)
    : deviceId(id), farm(f), location(loc), installDate(date), status(st) {}

SolarDevice::~SolarDevice() {}

void SolarDevice::setCommonFields(const std::string& id, const std::string& f, 
                                  const std::string& loc, const std::string& date, int st) {
    deviceId = id;
    farm = f;
    location = loc;
    installDate = date;
    status = st;
}

void SolarDevice::printCommonHeader() const {
    std::cout << "+----------+--------+------------+--------------+------------+----------+";
}

void SolarDevice::printCommonRow() const {
    std::cout << "| " << std::left << std::setw(8) << deviceId
              << " | " << std::setw(6) << getDeviceType()
              << " | " << std::setw(10) << farm
              << " | " << std::setw(12) << location
              << " | " << std::setw(10) << installDate
              << " | " << std::setw(8) << Utils::getStatusString(status);
}