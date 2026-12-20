#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include <vector>
#include <map>
#include "SolarDevice.h"

class FileManager {
public:
    static bool saveToCSV(const std::map<std::string, SolarDevice*>& devices, const std::string& filename);
    static bool loadFromCSV(std::map<std::string, SolarDevice*>& devices, const std::string& filename);
    static std::vector<std::string> split(const std::string& str, char delimiter);
};

#endif
