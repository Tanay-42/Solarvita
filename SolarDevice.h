#ifndef SOLARDEVICE_H
#define SOLARDEVICE_H

#include <string>
#include <fstream>

class SolarDevice {
protected:
    std::string deviceId;
    std::string farm;
    std::string location;
    std::string installDate;
    int status;

public:
    SolarDevice(const std::string& id, const std::string& f, const std::string& loc, 
                const std::string& date, int st);
    virtual ~SolarDevice();

    virtual double calculateEfficiency() const = 0;
    virtual bool detectFault() const = 0;
    virtual void displayInfo() const = 0;
    virtual void saveToCSV(std::ofstream& file) const = 0;
    virtual std::string getDeviceType() const = 0;

    std::string getDeviceId() const { return deviceId; }
    std::string getFarm() const { return farm; }
    std::string getLocation() const { return location; }
    std::string getInstallDate() const { return installDate; }
    int getStatus() const { return status; }
    void setStatus(int st) { status = st; }

    virtual void setCommonFields(const std::string& id, const std::string& f, 
                                 const std::string& loc, const std::string& date, int st);
    virtual void printCommonHeader() const;
    virtual void printCommonRow() const;
};

#endif